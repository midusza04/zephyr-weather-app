#ifndef ZEPHYR_DRIVERS_HUMIDITY_SENSOR_H_
#define ZEPHYR_DRIVERS_HUMIDITY_SENSOR_H_

#include <stdint.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>

struct humidity_sensor_config {
    int unused;
};

struct humidity_sensor_data {
    /* Humidity expressed in milli-percent. */
    uint32_t milli_humidity;
};


#endif /* ZEPHYR_DRIVERS_HUMIDITY_SENSOR_H_ */