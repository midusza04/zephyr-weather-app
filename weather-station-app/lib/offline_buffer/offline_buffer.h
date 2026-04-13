#ifndef OFFLINE_BUFFER_H
#define OFFLINE_BUFFER_H

#include <stdint.h>

/* Single sensor sample. */
struct weather_sensor_data {
    uint64_t timestamp;
    char device_id[32];
    double temperature;
    double humidity;
};

/* Enqueue a sample for later publishing. Returns 0 or a negative errno. */
int offline_buffer_enqueue(const struct weather_sensor_data *data);

/* Dequeue the oldest sample. Returns 0, or -EAGAIN if empty. */
int offline_buffer_dequeue(struct weather_sensor_data *data);

/* Peek at the oldest sample without removing it. Returns 0, or -EAGAIN if empty. */
int offline_buffer_peek(struct weather_sensor_data *data);

/* Returns 1 when empty, otherwise 0. */
int offline_buffer_is_empty(void);

/* Returns 1 when full, otherwise 0. */
int offline_buffer_is_full(void);

/* Drop all buffered samples. */
void offline_buffer_clear(void);

/* Returns current number of buffered samples. */
uint32_t offline_buffer_size(void);

#endif /* OFFLINE_BUFFER_H */