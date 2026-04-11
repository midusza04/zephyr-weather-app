#ifndef OFFLINE_BUFFER_H
#define OFFLINE_BUFFER_H

#include <stdint.h>

struct weather_sensor_data {
    char device_id[32];
    double temperature;
    double humidity;
};

int offline_buffer_enqueue(const struct weather_sensor_data *data);
int offline_buffer_dequeue(struct weather_sensor_data *data);
int offline_buffer_peek(struct weather_sensor_data *data);
int offline_buffer_is_empty(void);
int offline_buffer_is_full(void);
void offline_buffer_clear(void);
uint32_t offline_buffer_size(void);

#endif /* OFFLINE_BUFFER_H */