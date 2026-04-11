#include <zephyr/kernel.h>
#include <errno.h>

#include "offline_buffer.h"

#define OFFLINE_BUFFER_CAPACITY 32

K_MSGQ_DEFINE(offline_buffer_msgq, sizeof(struct weather_sensor_data), OFFLINE_BUFFER_CAPACITY, 4);

int offline_buffer_enqueue(const struct weather_sensor_data *data)
{
    if (data == NULL) {
        return -EINVAL; // Invalid argument
    }

    if (k_msgq_put(&offline_buffer_msgq, data, K_NO_WAIT) != 0) {
        return -ENOMEM; // Buffer is full
    }
    return 0;
}

int offline_buffer_peek(struct weather_sensor_data *data)
{
    if (data == NULL) {
        return -EINVAL; // Invalid argument
    }

    if (k_msgq_peek(&offline_buffer_msgq, data) != 0) {
        return -EAGAIN; // Buffer is empty
    }
    return 0;
}

int offline_buffer_dequeue(struct weather_sensor_data *data)
{
    if (data == NULL) {
        return -EINVAL; // Invalid argument
    }

    if (k_msgq_get(&offline_buffer_msgq, data, K_NO_WAIT) != 0) {
        return -EAGAIN; // Buffer is empty
    }
    return 0;
}

int offline_buffer_is_empty(void)
{
    return k_msgq_num_used_get(&offline_buffer_msgq) == 0;
}

int offline_buffer_is_full(void)
{
    return k_msgq_num_used_get(&offline_buffer_msgq) == OFFLINE_BUFFER_CAPACITY;
}

void offline_buffer_clear(void)
{
    k_msgq_purge(&offline_buffer_msgq);
}

uint32_t offline_buffer_size(void)
{
    return k_msgq_num_used_get(&offline_buffer_msgq);
}