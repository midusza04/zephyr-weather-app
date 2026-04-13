#include <zephyr/kernel.h>
#include <zephyr/net/socket.h>
#include <zephyr/net/mqtt.h>
#include <zephyr/net/net_ip.h>
#include <zephyr/random/random.h>
#include <zephyr/sys/printk.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>
#include <inttypes.h>

#include "publisher.h"

/* MQTT connection parameters. */
#define MQTT_CLIENTID       "weather-station-native-sim"
#define MQTT_BROKER_ADDR    "127.0.0.1"
#define MQTT_BROKER_PORT    1883
#define MQTT_TOPIC          "weather/station1/data"

/* Buffers used by Zephyr's MQTT client. */
#define APP_MQTT_BUFFER_SIZE 256
#define APP_PAYLOAD_BUFFER_SIZE 256

/* Single MQTT client instance for the application. */
static struct mqtt_client client;
static struct sockaddr_storage broker;
static uint8_t rx_buffer[APP_MQTT_BUFFER_SIZE];
static uint8_t tx_buffer[APP_MQTT_BUFFER_SIZE];
static struct zsock_pollfd fds[1];

/* Connection state is updated by the MQTT event handler. */
static bool mqtt_connected;

/* Fill sockaddr_storage based on the configured broker address/port. */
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

/* MQTT event callback. */
static void mqtt_event_handler(struct mqtt_client *const client, const struct mqtt_evt *evt)
{
    switch (evt->type) {
    case MQTT_EVT_CONNACK:
        if (evt->result != 0) {
            printk("MQTT connect failed: %d\n", evt->result);
            break;
        }
        mqtt_connected = true;
        printk("MQTT connected!\n");
        break;

    case MQTT_EVT_DISCONNECT:
        mqtt_connected = false;
        printk("MQTT disconnected: %d\n", evt->result);
        break;
    
    case MQTT_EVT_PUBACK:
        if (evt->result != 0) {
            printk("MQTT PUBACK error: %d\n", evt->result);
        } else {
            printk("MQTT PUBACK received for message ID: %u\n", evt->param.puback.message_id);
        }
        break;

    default:
        break;
    }
}

/* Initialize MQTT client configuration and internal buffers. */
int publisher_init(void)
{
    int rc;


    rc = broker_init();
    if (rc != 0) {
        printk("Failed to initialize broker details: %d\n", rc);
        return rc;
    }

    mqtt_client_init(&client);

    client.broker = &broker;
    client.evt_cb = mqtt_event_handler;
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

/* Connect and drive the MQTT state machine until CONNACK (or timeout). */
int publisher_connect(void)
{
    int rc = mqtt_connect(&client);
    if (rc != 0) {
        printk("Failed to connect to MQTT broker: %d\n", rc);
        return rc;
    }

    if (client.transport.type != MQTT_TRANSPORT_NON_SECURE) {
        printk("Unsupported transport type: %d\n", client.transport.type);
        return -ENOTSUP;
    }

    fds[0].fd = client.transport.tcp.sock;
    fds[0].events = ZSOCK_POLLIN;

    for(int i = 0; i < 10; i++) {

        rc = publisher_process();
        if (rc != 0 && rc != -EAGAIN) {
            printk("Error processing MQTT events: %d\n", rc);
            return rc;
        }
        if (mqtt_connected) {
            return 0;
        }
        k_sleep(K_MSEC(100));
    }

    return -ETIMEDOUT;
}

/* Poll the socket, feed incoming packets, and send keepalive pings. */
int publisher_process(void)
{
    int rc;
    int timeout_ms;

    timeout_ms = mqtt_keepalive_time_left(&client);
    if (timeout_ms < 0) {
        timeout_ms = 100;
    }

    if (timeout_ms > 100) {
        timeout_ms = 100;
    }

    rc = zsock_poll(fds, 1, timeout_ms);
    if (rc < 0) {
        printk("Poll error: %d\n", errno);
        return -errno;
    }
    if((rc > 0) && (fds[0].revents & ZSOCK_POLLIN)) {
        rc = mqtt_input(&client);
        if (rc != 0) {
            printk("MQTT input error: %d\n", rc);
            return rc;
        }
    }
    
    rc = mqtt_live(&client);
    if (rc != 0 && rc != -EAGAIN) {
        printk("MQTT live error: %d\n", rc);
        return rc;
    }
    return 0;
}

/* Publish JSON to the configured topic (QoS 0, no retain). */
int publisher_publish_json(const char *payload)
{
    if (!mqtt_connected) {
        printk("Cannot publish, MQTT not connected\n");
        return -ENOTCONN;
    }

    struct mqtt_publish_param param = {
        .message.topic.qos = MQTT_QOS_0_AT_MOST_ONCE,
        .message.topic.topic.utf8 = (uint8_t *)MQTT_TOPIC,
        .message.topic.topic.size = strlen(MQTT_TOPIC),
        .message.payload.data = (uint8_t *)payload,
        .message.payload.len = strlen(payload),
        .message_id = sys_rand32_get() & 0xFFFF,
        .dup_flag = 0,
        .retain_flag = 0
    };

    return mqtt_publish(&client, &param);
}

/* Convenience wrapper: formats sensor values into JSON and publishes them. */
int publisher_publish_sensor_data(uint64_t timestamp, const char *device_id, double temperature, double humidity)
{
    char payload[APP_PAYLOAD_BUFFER_SIZE];
    int rc = snprintf(payload, sizeof(payload),
                      "{\"timestamp\":%" PRIu64 ",\"device_id\":\"%s\",\"temperature\":%.2f,\"humidity\":%.2f}",
                      timestamp, device_id, temperature, humidity);
    if (rc < 0) {
        printk("Failed to format JSON payload: %d\n", rc);
        return rc;
    }

    return publisher_publish_json(payload);
}

/* Simple connection-status accessor (1/0 for convenient if() usage). */
int publisher_is_connected(void)
{
    return mqtt_connected ? 1 : 0;
}

/* Disconnect from broker; does nothing if already disconnected. */
int publisher_disconnect(void)
{
    if (!mqtt_connected) {
        return 0;
    }
    int rc = mqtt_disconnect(&client, NULL);
    if (rc != 0) {
        printk("Failed to disconnect from MQTT broker: %d\n", rc);
    }
    return rc;
}