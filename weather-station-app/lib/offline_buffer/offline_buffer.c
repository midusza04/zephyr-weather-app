#include <zephyr/kernel.h>
#include <errno.h>

#include "offline_buffer.h"

/* Capacity of the offline buffer. Capacity is intentionally small for the demo. */
#define OFFLINE_BUFFER_CAPACITY 5

/* Stores `struct weather_sensor_data` entries in FIFO order. */
K_MSGQ_DEFINE(offline_buffer_msgq, sizeof(struct weather_sensor_data), OFFLINE_BUFFER_CAPACITY, 4);

int offline_buffer_enqueue(const struct weather_sensor_data *data)
{
    if (data == NULL) {
        return -EINVAL; // Invalid argument
    }

    struct weather_sensor_data copy;

    if (k_msgq_put(&offline_buffer_msgq, data, K_NO_WAIT) != 0) {
        /* Buffer is full: drop one oldest entry and retry. */
        if(k_msgq_get(&offline_buffer_msgq, &copy, K_NO_WAIT) != 0) {
            if(k_msgq_put(&offline_buffer_msgq, data, K_NO_WAIT) != 0) {
                return -EAGAIN; // Buffer is still full after removing one item
            }
            return 0; // Successfully enqueued after removing one item
        }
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

int offline_buffer_is_empty(void)
{
    /* Non-zero means empty (convenient for if (!empty) checks). */
    return k_msgq_num_used_get(&offline_buffer_msgq) == 0;
}

uint32_t offline_buffer_size(void)
{
    return k_msgq_num_used_get(&offline_buffer_msgq);
}