#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

#include "publisher.h"

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "publisher.h"

// int main(void)
// {
//     int rc;

//     printk("Weather station MQTT test start\n");

//     rc = publisher_init();
//     if (rc != 0) {
//         printk("publisher_init failed: %d\n", rc);
//         return 0;
//     }

//     rc = publisher_connect();
//     if (rc != 0) {
//         printk("publisher_connect failed: %d\n", rc);
//         return 0;
//     }

//     rc = publisher_publish_test();
//     if (rc != 0) {
//         printk("publisher_publish_test failed: %d\n", rc);
//     } else {
//         printk("Test publish sent\n");
//     }

//     while (1) {
//         publisher_process();
//         k_sleep(K_MSEC(200));
//     }

//     return 0;
// }


#define TEMP_NODE DT_NODELABEL(temp_sensor0)
#define HUM_NODE  DT_NODELABEL(humidity_sensor0)

int main(void)
{
    const struct device *temp_dev = DEVICE_DT_GET(TEMP_NODE);
    const struct device *hum_dev  = DEVICE_DT_GET(HUM_NODE);

    if (!device_is_ready(temp_dev)) {
        printk("Temperature sensor not ready\n");
        return 0;
    }

    if (!device_is_ready(hum_dev)) {
        printk("Humidity sensor not ready\n");
        return 0;
    }

    printk("Weather station started with two separate sensors\n");

    while (1) {
        struct sensor_value temp;
        struct sensor_value hum;
        int rc;

        rc = sensor_sample_fetch(temp_dev);
        if (rc == 0) {
            rc = sensor_channel_get(temp_dev, SENSOR_CHAN_AMBIENT_TEMP, &temp);
        }
        if (rc != 0) {
            printk("Temperature read failed: %d\n", rc);
            k_sleep(K_SECONDS(2));
            continue;
        }

        rc = sensor_sample_fetch(hum_dev);
        if (rc == 0) {
            rc = sensor_channel_get(hum_dev, SENSOR_CHAN_HUMIDITY, &hum);
        }
        if (rc != 0) {
            printk("Humidity read failed: %d\n", rc);
            k_sleep(K_SECONDS(2));
            continue;
        }

        printk("Temp: %d.%06d C | Hum: %d.%06d %%\n",
               temp.val1, temp.val2,
               hum.val1, hum.val2);

        k_sleep(K_SECONDS(2));
    }

    return 0;
}