#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/sys/printk.h>

int main(void)
{
    const struct device *temp = DEVICE_DT_GET_ONE(custom_temperature_sensor);

    printk("Weather Station standalone app start\n");

    if (!device_is_ready(temp)) {
        printk("Temperature sensor is not ready\n");
        return 0;
    }

    while (1) {
        struct sensor_value t;
        int err = sensor_sample_fetch(temp);

        if (err == 0) {
            err = sensor_channel_get(temp, SENSOR_CHAN_AMBIENT_TEMP, &t);
        }

        if (err == 0) {
            printk("Temperature: %d.%03d C\n", t.val1, t.val2 / 1000);
        } else {
            printk("Sensor read error: %d\n", err);
        }

        k_sleep(K_SECONDS(5));
    }

    return 0;
}