#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <errno.h>

#define DT_DRV_COMPAT custom_humidity_sensor

/* Runtime data for the simulated humidity sensor. */
struct humidity_sim_data {
    int32_t hum_milli_pct;
    uint32_t step;
};

/* Fetch a new humidity sample. */
static int humidity_sim_sample_fetch(const struct device *dev, enum sensor_channel chan)
{
    struct humidity_sim_data *data = dev->data;

    if (chan != SENSOR_CHAN_ALL && chan != SENSOR_CHAN_HUMIDITY) {
        return -ENOTSUP;
    }

    data->step++;
    data->hum_milli_pct = 20000 + ((int32_t)(data->step % 8) - 4) * 1200;

    return 0;
}

/* Convert the last fetched sample into Zephyr's `sensor_value` format. */
static int humidity_sim_channel_get(const struct device *dev,
                                    enum sensor_channel chan,
                                    struct sensor_value *val)
{
    struct humidity_sim_data *data = dev->data;

    if (chan != SENSOR_CHAN_HUMIDITY) {
        return -ENOTSUP;
    }

    val->val1 = data->hum_milli_pct / 1000;
    val->val2 = (data->hum_milli_pct % 1000) * 1000;
    return 0;
}

/* Driver init hook: set an initial humidity value. */
static int humidity_sim_init(const struct device *dev)
{
    struct humidity_sim_data *data = dev->data;
    data->hum_milli_pct = 20000;
    data->step = 0;
    return 0;
}

static const struct sensor_driver_api humidity_sim_api = {
    .sample_fetch = humidity_sim_sample_fetch,
    .channel_get = humidity_sim_channel_get,
};

#define HUMIDITY_SIM_DEFINE(inst)                              \
    static struct humidity_sim_data humidity_sim_data_##inst;  \
    DEVICE_DT_INST_DEFINE(inst,                                \
                          humidity_sim_init,                   \
                          NULL,                                \
                          &humidity_sim_data_##inst,           \
                          NULL,                                \
                          POST_KERNEL,                         \
                          CONFIG_SENSOR_INIT_PRIORITY,         \
                          &humidity_sim_api);

DT_INST_FOREACH_STATUS_OKAY(HUMIDITY_SIM_DEFINE)