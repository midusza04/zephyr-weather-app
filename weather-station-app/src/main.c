#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

#include "publisher.h"

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "publisher.h"

int main(void)
{
    int rc;

    printk("Weather station MQTT test start\n");

    rc = publisher_init();
    if (rc != 0) {
        printk("publisher_init failed: %d\n", rc);
        return 0;
    }

    rc = publisher_connect();
    if (rc != 0) {
        printk("publisher_connect failed: %d\n", rc);
        return 0;
    }

    rc = publisher_publish_test();
    if (rc != 0) {
        printk("publisher_publish_test failed: %d\n", rc);
    } else {
        printk("Test publish sent\n");
    }

    while (1) {
        publisher_process();
        k_sleep(K_MSEC(200));
    }

    return 0;
}

// int main(void)
// {
//     const struct device *temp = DEVICE_DT_GET_ONE(custom_temperature_sensor);

//     printk("Weather Station standalone app start\n");

//     if (!device_is_ready(temp)) {
//         printk("Temperature sensor is not ready\n");
//         return 0;
//     }

//     while (1) {
//         struct sensor_value t;
//         int err = sensor_sample_fetch(temp);

//         if (err == 0) {
//             err = sensor_channel_get(temp, SENSOR_CHAN_AMBIENT_TEMP, &t);
//         }

//         if (err == 0) {
//             printk("Temperature: %d.%03d C\n", t.val1, t.val2 / 1000);
//         } else {
//             printk("Sensor read error: %d\n", err);
//         }

//         k_sleep(K_SECONDS(5));
//     }

//     return 0;
// }