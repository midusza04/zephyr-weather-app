#ifndef PUBLISHER_H_
#define PUBLISHER_H_

#include <stdint.h>


/* Initialize internal MQTT client state (call once at boot). */
int publisher_init(void);

/* Connect to the configured MQTT broker. */
int publisher_connect(void);

/* Returns 1 if connected, otherwise 0. */
int publisher_is_connected(void);

/* Disconnect if connected. */
int publisher_disconnect(void);

/* Publish a pre-formatted JSON payload. */
int publisher_publish_json(const char *payload);

/* Helper that formats sensor readings into JSON and publishes them. */
int publisher_publish_sensor_data(uint64_t timestamp, const char *device_id, double temperature, double humidity);

/* Process MQTT input/keepalive. */
int publisher_process(void);


#endif /* PUBLISHER_H_ */