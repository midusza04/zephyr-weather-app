#ifndef PUBLISHER_H_
#define PUBLISHER_H_

#ifdef __cplusplus
extern "C" {
#endif

int publisher_init(void);
int publisher_connect(void);
int publisher_publish_test(void);
int publisher_publish_json(const char *payload);
void publisher_process(void);
int publisher_is_connected(void);
int publisher_disconnect(void);

#ifdef __cplusplus
}
#endif

#endif /* PUBLISHER_H_ */