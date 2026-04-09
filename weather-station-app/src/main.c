#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

#include "publisher.h"

#define TEMP_NODE DT_NODELABEL(temp_sensor0)
#define HUM_NODE  DT_NODELABEL(humidity_sensor0)

#define PUBLISH_INTERVAL_MS 2000

int main(void)
{
    const struct device *temp_dev = DEVICE_DT_GET(TEMP_NODE);
    const struct device *hum_dev  = DEVICE_DT_GET(HUM_NODE);

    int rc;
    int next_publish_ms;

    if (!device_is_ready(temp_dev)) {
        printk("Temperature sensor device not ready\n");
        return -ENODEV;
    }

    if (!device_is_ready(hum_dev)) {
        printk("Humidity sensor device not ready\n");
        return -ENODEV;
    }
    printk("Devices are ready\n");

    rc = publisher_init();
    if (rc != 0) {
        printk("Publisher initialization failed: %d\n", rc);
        return rc;
    }

    rc = publisher_connect();
    if (rc != 0) {
        printk("Publisher connect failed: %d\n", rc);
        return rc;
    }

    printk("Publisher initialized\n");
    next_publish_ms = k_uptime_get() + PUBLISH_INTERVAL_MS;
    while(1){
        int now_ms = k_uptime_get();

        rc = publisher_process();
        if (rc != 0 && rc != -EAGAIN) {
            printk("Publisher process failed: %d\n", rc);
            return rc;
        }

        if (now_ms >= next_publish_ms) {
            double temperature, humidity;
            struct sensor_value temp_val, hum_val;

            rc = sensor_sample_fetch(temp_dev);
            if (rc == 0) {
                rc = sensor_channel_get(temp_dev, SENSOR_CHAN_AMBIENT_TEMP, &temp_val);
            }
            if (rc != 0) {
                printk("Failed to get temperature value: %d\n", rc);
                next_publish_ms = k_uptime_get() + PUBLISH_INTERVAL_MS;
                k_sleep(K_SECONDS(1));
                continue;
            }

            rc = sensor_sample_fetch(hum_dev);
            if (rc == 0) {
                rc = sensor_channel_get(hum_dev, SENSOR_CHAN_HUMIDITY, &hum_val);
            }
            if (rc != 0) {
                printk("Failed to get humidity value: %d\n", rc);
                next_publish_ms = k_uptime_get() + PUBLISH_INTERVAL_MS;
                k_sleep(K_SECONDS(1));
                continue;
            }

            temperature = temp_val.val1 + temp_val.val2 / 1000000.0;
            humidity = hum_val.val1 + hum_val.val2 / 1000000.0;

            rc = publisher_publish_sensor_data("simulated sensors", temperature, humidity);
            if (rc != 0) {
                printk("Failed to publish sensor data: %d\n", rc);
            } else {
                printk("Published sensor data: temperature=%.2f C, humidity=%.2f %%\n", temperature, humidity);
            }

            next_publish_ms = k_uptime_get() + PUBLISH_INTERVAL_MS;
        }
    }

    return 0;
}