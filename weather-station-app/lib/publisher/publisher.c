#include <zephyr/kernel.h>
#include <zephyr/net/socket.h>
#include <zephyr/net/mqtt.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/random/random.h>
#include <zephyr/sys/printk.h>
#include <string.h>
#include <errno.h>

#include "publisher.h"

#define MQTT_CLIENTID       "weather-station-native-sim"
#define MQTT_BROKER_ADDR    "127.0.0.1"
#define MQTT_BROKER_PORT    1883
#define MQTT_TOPIC          "weather/station1/data"

#define APP_MQTT_BUFFER_SIZE 256
#define APP_PAYLOAD_BUFFER_SIZE 256

static struct mqtt_client client;
static struct sockaddr_storage broker;
static uint8_t rx_buffer[APP_MQTT_BUFFER_SIZE];
static uint8_t tx_buffer[APP_MQTT_BUFFER_SIZE];
static struct zsock_pollfd fds[1];

static bool mqtt_connected;

static void mqtt_evt_handler(struct mqtt_client *const c,
                             const struct mqtt_evt *evt)
{
    ARG_UNUSED(c);

    switch (evt->type) {
    case MQTT_EVT_CONNACK:
        if (evt->result == 0) {
            printk("MQTT connected\n");
            mqtt_connected = true;
        } else {
            printk("MQTT connect failed: %d\n", evt->result);
            mqtt_connected = false;
        }
        break;

    case MQTT_EVT_DISCONNECT:
        printk("MQTT disconnected: %d\n", evt->result);
        mqtt_connected = false;
        break;

    case MQTT_EVT_PUBACK:
        printk("MQTT PUBACK id=%u\n", evt->param.puback.message_id);
        break;

    default:
        break;
    }
}

static int broker_init(void)
{
    struct sockaddr_in *broker4 = (struct sockaddr_in *)&broker;

    broker4->sin_family = AF_INET;
    broker4->sin_port = htons(MQTT_BROKER_PORT);

    if (zsock_inet_pton(AF_INET, MQTT_BROKER_ADDR, &broker4->sin_addr) != 1) {
        return -EINVAL;
    }

    return 0;
}

int publisher_init(void)
{
    int rc;

    mqtt_client_init(&client);

    rc = broker_init();
    if (rc != 0) {
        printk("broker_init failed: %d\n", rc);
        return rc;
    }

    client.broker = &broker;
    client.evt_cb = mqtt_evt_handler;
    client.client_id.utf8 = (uint8_t *)MQTT_CLIENTID;
    client.client_id.size = strlen(MQTT_CLIENTID);
    client.password = NULL;
    client.user_name = NULL;
    client.protocol_version = MQTT_VERSION_3_1_1;

    client.rx_buf = rx_buffer;
    client.rx_buf_size = sizeof(rx_buffer);
    client.tx_buf = tx_buffer;
    client.tx_buf_size = sizeof(tx_buffer);

    client.transport.type = MQTT_TRANSPORT_NON_SECURE;

    mqtt_connected = false;

    return 0;
}

int publisher_connect(void)
{
    int rc;

    rc = mqtt_connect(&client);
    if (rc != 0) {
        printk("mqtt_connect failed: %d\n", rc);
        return rc;
    }

    if (client.transport.type != MQTT_TRANSPORT_NON_SECURE) {
        return -ENOTSUP;
    }

    fds[0].fd = client.transport.tcp.sock;
    fds[0].events = ZSOCK_POLLIN;

    /* daj klientowi chwile na CONNACK */
    for (int i = 0; i < 10; ++i) {
        publisher_process();
        if (mqtt_connected) {
            return 0;
        }
        k_sleep(K_MSEC(100));
    }

    return mqtt_connected ? 0 : -ETIMEDOUT;
}

void publisher_process(void)
{
    int rc;

    if (client.transport.type != MQTT_TRANSPORT_NON_SECURE) {
        return;
    }

    rc = zsock_poll(fds, 1, 10);
    if (rc < 0) {
        printk("poll error: %d\n", errno);
        return;
    }

    if ((rc > 0) && (fds[0].revents & ZSOCK_POLLIN)) {
        rc = mqtt_input(&client);
        if (rc != 0) {
            printk("mqtt_input error: %d\n", rc);
        }
    }

    rc = mqtt_live(&client);
    if (rc != 0 && rc != -EAGAIN) {
        printk("mqtt_live error: %d\n", rc);
    }
}

int publisher_publish_json(const char *payload)
{
    struct mqtt_publish_param param;

    if (!mqtt_connected) {
        return -ENOTCONN;
    }

    memset(&param, 0, sizeof(param));

    param.message.topic.qos = MQTT_QOS_0_AT_MOST_ONCE;
    param.message.topic.topic.utf8 = (uint8_t *)MQTT_TOPIC;
    param.message.topic.topic.size = strlen(MQTT_TOPIC);

    param.message.payload.data = (uint8_t *)payload;
    param.message.payload.len = strlen(payload);

    param.message_id = sys_rand32_get();
    param.dup_flag = 0;
    param.retain_flag = 0;

    return mqtt_publish(&client, &param);
}

int publisher_publish_test(void)
{
    static const char payload[] =
        "{\"device_id\":\"station1\",\"status\":\"hello from native_sim\"}";

    return publisher_publish_json(payload);
}

int publisher_is_connected(void)
{
    return mqtt_connected ? 1 : 0;
}

int publisher_disconnect(void)
{
    int rc = mqtt_disconnect(&client, NULL);
    mqtt_connected = false;
    return rc;
}