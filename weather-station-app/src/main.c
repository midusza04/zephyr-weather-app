#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

#include "publisher.h"
#include "offline_buffer.h"

/* Devicetree node labels for the sensors. */
#define TEMP_NODE DT_NODELABEL(temp_sensor0)
#define HUM_NODE  DT_NODELABEL(humidity_sensor0)

/* Timing knobs for the main loop. */
#define PUBLISH_INTERVAL_MS 2000
#define RECONNECT_INTERVAL_MS 3000

int main(void)
{
    /* Resolve device pointers from devicetree at runtime. */
    const struct device *temp_dev = DEVICE_DT_GET(TEMP_NODE);
    const struct device *hum_dev  = DEVICE_DT_GET(HUM_NODE);

    int rc;
    int64_t next_publish_ms;
    int64_t next_reconnect_ms;

    /* Check if the sensor devices are ready. */
    if (!device_is_ready(temp_dev)) {
        printk("Temperature sensor device not ready\n");
        return -ENODEV;
    }

    if (!device_is_ready(hum_dev)) {
        printk("Humidity sensor device not ready\n");
        return -ENODEV;
    }
    printk("Devices are ready\n");

    /* Initialize publisher subsystem and attempt an initial connect. */
    rc = publisher_init();
    if (rc != 0) {
        printk("Publisher initialization failed: %d\n", rc);
        return rc;
    }

    rc = publisher_connect();
    if (rc != 0) {
        printk("Publisher connect failed: %d\n", rc);
    } else {
        printk("Publisher connected\n");
    }

    /* Next deadlines for periodic work. */
    next_publish_ms = k_uptime_get() + PUBLISH_INTERVAL_MS;
    next_reconnect_ms = k_uptime_get() + RECONNECT_INTERVAL_MS;
  
    while(1){
        int64_t now_ms = k_uptime_get();

        if (publisher_is_connected()) {
            /* Process the publisher. */
            rc = publisher_process();
            if (rc != 0 && rc != -EAGAIN) {
                printk("Publisher process failed: %d\n", rc);
            }

            /* Flush buffered sensor samples while the connection is OK. */
            while(publisher_is_connected() && !offline_buffer_is_empty()) {
                struct weather_sensor_data data;
                rc = offline_buffer_peek(&data);
                if (rc != 0) {
                    printk("Failed to peek offline buffer: %d\n", rc);
                    break;
                }

                rc = publisher_publish_sensor_data(data.timestamp, data.device_id, data.temperature, data.humidity);
                if (rc != 0) {
                    printk("Failed to publish buffered sensor data: %d\n", rc);
                    break;
                }

                rc = offline_buffer_dequeue(&data);
                if (rc != 0) {
                    printk("Failed to dequeue offline buffer: %d\n", rc);
                    break;
                }

                printk("Published buffered sensor data: device_id=%s, temperature=%.2f C, humidity=%.2f %%\n",
                       data.device_id, data.temperature, data.humidity);
            }
        } else if (now_ms >= next_reconnect_ms) {
            /* No connection: periodically retry connect. */
            printk("MQTT not connected, attempting to reconnect...\n");
            rc = publisher_connect();
            if (rc != 0) {
                printk("Publisher reconnect failed: %d\n", rc);
            } else {
                printk("Publisher reconnected\n");
            }
            next_reconnect_ms = k_uptime_get() + RECONNECT_INTERVAL_MS;
        }

        if (now_ms >= next_publish_ms) {
            /* Time to sample sensors and attempt to publish the reading. */
            double temperature, humidity;
            struct sensor_value temp_val, hum_val;

            rc = sensor_sample_fetch(temp_dev);
            if (rc == 0) {
                rc = sensor_channel_get(temp_dev, SENSOR_CHAN_AMBIENT_TEMP, &temp_val);
            }
            if (rc != 0) {
                printk("Failed to get temperature value: %d\n", rc);
                next_publish_ms = k_uptime_get() + PUBLISH_INTERVAL_MS;
                k_sleep(K_MSEC(100));
                continue;
            }

            rc = sensor_sample_fetch(hum_dev);
            if (rc == 0) {
                rc = sensor_channel_get(hum_dev, SENSOR_CHAN_HUMIDITY, &hum_val);
            }
            if (rc != 0) {
                printk("Failed to get humidity value: %d\n", rc);
                next_publish_ms = k_uptime_get() + PUBLISH_INTERVAL_MS;
                k_sleep(K_MSEC(100));
                continue;
            }

            temperature = temp_val.val1 + temp_val.val2 / 1000000.0;
            humidity = hum_val.val1 + hum_val.val2 / 1000000.0;

            /* Use a single struct for both live publish retries and offline enqueue. */
            struct weather_sensor_data current_data = {
                .timestamp = k_uptime_get(),
                .device_id = "simulated sensors",
                .temperature = temperature,
                .humidity = humidity
            };

            if (publisher_is_connected()) {
                /* Connected: try to publish immediately, buffer on failure. */
                rc = publisher_publish_sensor_data(k_uptime_get(), "simulated sensors", temperature, humidity);
                if (rc != 0) {
                    printk("Failed to publish sensor data: %d\n", rc);
                    rc = offline_buffer_enqueue(&current_data);
                    if (rc != 0) {
                        printk("Failed to enqueue sensor data: %d\n", rc);
                    }
                } else {
                    printk("Published sensor data live: temperature=%.2f C, humidity=%.2f %%\n", temperature, humidity);
                }
            } else {
                /* Disconnected: always enqueue for later publishing. */
                rc = offline_buffer_enqueue(&current_data);
                if (rc != 0) {
                    printk("Failed to enqueue sensor data: %d\n", rc);
                } else {
                printk("Enqueued sensor data to offline buffer: temperature=%.2f C, humidity=%.2f %% || total=%d\n", temperature, humidity, offline_buffer_size());
                }
            }

            next_publish_ms = k_uptime_get() + PUBLISH_INTERVAL_MS;
        }
        k_sleep(K_MSEC(100));
    }

    return 0;
}