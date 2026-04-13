#ifndef ZEPHYR_DRIVERS_TEMPERATURE_SENSOR_H_
#define ZEPHYR_DRIVERS_TEMPERATURE_SENSOR_H_

#include <stdint.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

struct temperature_sensor_config {
    int unused;
};

struct temperature_sensor_data {
    /* Temperature value expressed in milli-degrees Celsius. */
    uint32_t milli_c;
};


#endif /* ZEPHYR_DRIVERS_TEMPERATURE_SENSOR_H_ */