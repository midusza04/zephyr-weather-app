#define DT_DRV_COMPAT custom_temperature_sensor

#include <errno.h>
#include <zephyr/logging/log.h>

#include "temperature_sensor.h"

LOG_MODULE_REGISTER(custom_temperature_sensor);


/* Fetch a new sample.*/
static int temperature_sensor_sample_fetch(const struct device *dev,
                                           enum sensor_channel chan)
{
    struct temperature_sensor_data *data = dev->data;

    if ((chan != SENSOR_CHAN_ALL) && (chan != SENSOR_CHAN_AMBIENT_TEMP)) {
        return -ENOTSUP;
    }

    /* Simulate a temperature change between 20.0 and 30.0 C. */
    data->milli_c += 250;
    if (data->milli_c > 30000) {
        data->milli_c = 20000;
    }

    return 0;
}

/* Convert the last fetched sample into Zephyr's `sensor_value` format. */
static int temperature_sensor_channel_get(const struct device *dev,
                                          enum sensor_channel chan,
                                          struct sensor_value *val)
{
    const struct temperature_sensor_data *data = dev->data;

    if (chan != SENSOR_CHAN_AMBIENT_TEMP) {
        return -ENOTSUP;
    }

    val->val1 = data->milli_c / 1000;
    val->val2 = (data->milli_c % 1000) * 1000;

    return 0;
}

/* Driver init hook: set an initial temperature value. */
static int temperature_sensor_init(const struct device *dev)
{
    struct temperature_sensor_data *data = dev->data;

    ARG_UNUSED(dev);
    data->milli_c = 20000; /* Start at 20.0 C */
    LOG_INF("Custom simulated temperature sensor initialized");

    return 0;
}

static const struct sensor_driver_api temperature_sensor_api = {
    .sample_fetch = temperature_sensor_sample_fetch,
    .channel_get = temperature_sensor_channel_get,
};

#define TEMPERATURE_SENSOR_DEFINE(inst)                                            \
    static struct temperature_sensor_data temperature_sensor_data_##inst;          \
    static const struct temperature_sensor_config temperature_sensor_cfg_##inst = {\
        .unused = 0,                                                               \
    };                                                                             \
    DEVICE_DT_INST_DEFINE(inst,                                                    \
                          temperature_sensor_init,                                 \
                          NULL,                                                    \
                          &temperature_sensor_data_##inst,                         \
                          &temperature_sensor_cfg_##inst,                          \
                          POST_KERNEL,                                             \
                          CONFIG_SENSOR_INIT_PRIORITY,                             \
                          &temperature_sensor_api);

DT_INST_FOREACH_STATUS_OKAY(TEMPERATURE_SENSOR_DEFINE)