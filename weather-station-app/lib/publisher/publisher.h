#ifndef PUBLISHER_H_
#define PUBLISHER_H_

#ifdef __cplusplus
extern "C" {
#endif

int publisher_init(void);
int publisher_connect(void);
int publisher_is_connected(void);
int publisher_disconnect(void);

int publisher_publish_json(const char *payload);
int publisher_publish_sensor_data(const char *device_id, double temperature, double humidity);
int publisher_process(void);


#ifdef __cplusplus
}
#endif

#endif /* PUBLISHER_H_ */