/*
 * Copyright (c) 2023 Beechwoods Software
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#if 1
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_config.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/net/socket.h>
#include <zephyr/net/mqtt.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel/thread_stack.h>
#include <zephyr/net/conn_mgr_monitor.h>
LOG_MODULE_REGISTER(main_app, LOG_LEVEL_INF);

// Wi-Fi Configuration
#define WIFI_SSID CONFIG_WIFI_SSID
#define WIFI_PSK  CONFIG_WIFI_PSK

// MQTT Configuration
#define SERVER_ADDR    "192.168.237.109" // IP of the PC running Mosquitto
#define SERVER_PORT    1883
#define MQTT_CLIENTID  "pico2w_client"
// #define MQTT_TOPIC "temperature/topic"
#define MQTT_TOPIC_PUB "pico/temperature"
#define MQTT_TOPIC_SUB "pico/ledblink"
static struct mqtt_client client;
static uint8_t rx_buffer[1024];
static uint8_t tx_buffer[1024];
static struct sockaddr_storage broker;
static bool mqtt_connected = false;

// temperature sensor node
#define DIE_TEMP_ALIAS DT_ALIAS(dietemp0)
#define LED0_NODE      DT_ALIAS(led0)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

static const struct device *die_temp_sensor = DEVICE_DT_GET(DIE_TEMP_ALIAS);
int id=1;
#define MAX_PAYLOAD_LEN 64
static const struct mqtt_topic subscribe_topic = {.topic =
    {
	.utf8 = MQTT_TOPIC_SUB,
	.size = strlen(MQTT_TOPIC_SUB),
    },
    .qos = MQTT_QOS_0_AT_MOST_ONCE};

static struct mqtt_subscription_list sub_list = {
    .list = (struct mqtt_topic *)&subscribe_topic, .list_count = 1, .message_id = 1};

static void mqtt_evt_handler(struct mqtt_client *const c, const struct mqtt_evt *evt)
{
    switch (evt->type) {
	case MQTT_EVT_CONNACK:
	    if (evt->result == 0) {
		mqtt_connected = true;
		LOG_INF("Connected to MQTT broker!");
		// Subscribe to LED control topic
		int rc = mqtt_subscribe(c, &sub_list);
		if (rc) {
		    LOG_ERR("Failed to subscribe: %d", rc);
		} else {
		    LOG_INF("Subscribed to topic: pico/ledblink");
		}
	    } else {
		LOG_ERR("MQTT connect failed: %d", evt->result);
	    }
	    break;
	case MQTT_EVT_DISCONNECT:
	    mqtt_connected = false;
	    LOG_INF("Disconnected from broker");
	    break;

	case MQTT_EVT_PUBLISH: {
				   const struct mqtt_publish_param *p = &evt->param.publish;
				   char msg[MAX_PAYLOAD_LEN + 1] = {0}; // Pre-allocate fixed buffer

				   int len = mqtt_read_publish_payload(
					   c, msg, MIN(p->message.payload.len, MAX_PAYLOAD_LEN));

				   if (len < 0) {
				       LOG_ERR("Failed to read payload: %d", len);
				       return;
				   }

				   msg[len] = '\0'; // Null-terminate the received string

				   LOG_INF("Pico2w_subscriber received message from Node.js: %s\n", msg);

				   if (strcmp(msg, "on") == 0) {
				       gpio_pin_set_dt(&led, 1);
				       LOG_INF("LED turned ON\n");
				   } else if (strcmp(msg, "off") == 0) {
				       gpio_pin_set_dt(&led, 0);
				       LOG_INF("LED turned OFF\n");
				   } else {
				       printk("Unknown command: %s\n", msg);
				   } 
				   break;
			       }
	case MQTT_EVT_SUBACK:
			       printk("Subscription acknowledged\n");
			       break;
	case MQTT_EVT_PUBACK:
	case MQTT_EVT_PUBREC:
	case MQTT_EVT_PUBREL:
	case MQTT_EVT_PUBCOMP:
	case MQTT_EVT_UNSUBACK:
	case MQTT_EVT_PINGRESP:
			       break;
	default:
			       break;
    }
}

static void prepare_broker(void)
{
    struct sockaddr_in *broker4 = (struct sockaddr_in *)&broker;
    broker4->sin_family = AF_INET;
    broker4->sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, SERVER_ADDR, &broker4->sin_addr);
}

static void mqtt_poll_loop_until_connected(void)
{
    int64_t start = k_uptime_get();
    const int64_t timeout = 5000; // 5 seconds

    while (!mqtt_connected && (k_uptime_get() - start < timeout)) {
	mqtt_input(&client);
	mqtt_live(&client);
	k_sleep(K_MSEC(100));
    }
    if (!mqtt_connected) {
	LOG_ERR("Timeout waiting for MQTT CONNACK");
    }
}

static void mqtt_init_and_connect(void)
{
    prepare_broker();
    mqtt_client_init(&client);
    client.broker = &broker;
    client.evt_cb = mqtt_evt_handler;
    client.client_id.utf8 = (uint8_t *)MQTT_CLIENTID;
    client.client_id.size = strlen(MQTT_CLIENTID);
    client.protocol_version = MQTT_VERSION_3_1_1;
    client.rx_buf = rx_buffer;
    client.rx_buf_size = sizeof(rx_buffer);
    client.tx_buf = tx_buffer;
    client.tx_buf_size = sizeof(tx_buffer);
    client.transport.type = MQTT_TRANSPORT_NON_SECURE;
    int rc = mqtt_connect(&client);
    if (rc != 0) {
	LOG_ERR("mqtt_connect failed: %d", rc);
	return;
    }

    mqtt_poll_loop_until_connected();

    if (!mqtt_connected) {
	LOG_ERR("MQTT connection not established. Aborting publish.");
	return;
    }

}
static void mqtt_publish_data(void)
{   struct sensor_value val;
    char temp_buf[128];
    double temp;
    while (1) { // get tmperature
	int rc = sensor_sample_fetch(die_temp_sensor);
	if (rc) {
	    printk("Failed to fetch sample (%d)\n", rc);
	} else {
	    rc = sensor_channel_get(die_temp_sensor, SENSOR_CHAN_DIE_TEMP, &val);
	    if (rc) {
		printk("Failed to get data (%d)\n", rc);
	    } else {
		temp = sensor_value_to_double(&val);
	/*	snprintf(temp_buf, sizeof(temp_buf),
			"CPU Die temperature[%s]: %.1f °C", die_temp_sensor->name,
			temp);*/
		snprintf(temp_buf, sizeof(temp_buf),"id:%s;pub:%s;temp:%.2lf",client.client_id.utf8 ? client.client_id.utf8 : "zephyr_sub",MQTT_TOPIC_SUB ? MQTT_TOPIC_SUB : "null",temp);
	    }
	}
	struct mqtt_publish_param pub_param = {
	    .message = {.topic = {.topic =
		{
		    .utf8 = (uint8_t *)MQTT_TOPIC_PUB,
		    .size = strlen(MQTT_TOPIC_PUB),
		},
		.qos = MQTT_QOS_0_AT_MOST_ONCE},
	    .payload = {.data = (uint8_t *)temp_buf,
		.len = strlen(temp_buf)}},
	    .message_id = id++,
	    .dup_flag = 0,
	    .retain_flag = 0,
	};
	rc = mqtt_publish(&client, &pub_param);
	if (rc != 0) {
	    LOG_ERR("mqtt_publish failed: %d", rc);
	} else {
	    LOG_INF("Published: %s ", temp_buf);
	}
	k_sleep(K_SECONDS(5));
    }
    k_sleep(K_SECONDS(5));
    mqtt_disconnect(&client);
}

// thread creation for publisher
//LOG_MODULE_REGISTER(mqtt_pub_thread, LOG_LEVEL_INF);
#define PUB_STACK_SIZE 2048
#define PUB_PRIORITY 5

K_THREAD_STACK_DEFINE(pub_stack_area, PUB_STACK_SIZE);
struct k_thread pub_thread_data;

void mqtt_publisher_thread(void *arg1, void *arg2, void *arg3)
{  while (1) {
    mqtt_live(&client);
    mqtt_publish_data();
    k_sleep(K_MSEC(2000)); 
	     }
}

void main(void)
{  int ret;
    if (!gpio_is_ready_dt(&led)) {
	return 0;
    }
    ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_LOW);
    if (ret < 0) {
	return 0;
    }
    const struct device *cdc_dev;
    // Enable USB CDC
    ret = usb_enable(NULL);
    if (ret != 0) {
	printk("USB enable failed: %d\n", ret);
	return;
    }
    cdc_dev = device_get_binding("CDC_ACM_0");
    if (!cdc_dev) {
	printk("CDC ACM device not found\n");
	return;
    }
    printk("Waiting for USB CDC terminal connection...\n");
    uint32_t dtr = 0;
    while (uart_line_ctrl_get(cdc_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
	k_sleep(K_MSEC(100));
    }
    printk("USB CDC Virtual COM Port Ready!\n");
    struct net_if *iface = net_if_get_default();
    LOG_INF("Connecting to Wi-Fi as STA...");

    struct wifi_connect_req_params wifi_params = {
	.ssid = WIFI_SSID,
	.ssid_length = strlen(WIFI_SSID),
	.psk = WIFI_PSK,
	.psk_length = strlen(WIFI_PSK),
	.channel = WIFI_CHANNEL_ANY,
	.security = WIFI_SECURITY_TYPE_PSK,
	.band = WIFI_FREQ_BAND_2_4_GHZ,
	.mfp = WIFI_MFP_OPTIONAL,
    };
    ret = net_mgmt(NET_REQUEST_WIFI_CONNECT, iface, &wifi_params, sizeof(wifi_params));
    if (ret != 0) {
	LOG_ERR("Wi-Fi connection failed: %d", ret);
	return;
    }
    LOG_INF("Connected to SSID: %s", WIFI_SSID);
    k_sleep(K_SECONDS(5)); // Wait for IP via DHCP
			   // die temp sensor
    if (!device_is_ready(die_temp_sensor)) {
	printk("Die temperature sensor not ready!\n");
	return 1;
    }
    k_thread_create(&pub_thread_data, pub_stack_area, K_THREAD_STACK_SIZEOF(pub_stack_area), mqtt_publisher_thread,
	    NULL, NULL, NULL,PUB_PRIORITY, 0, K_NO_WAIT);

    mqtt_init_and_connect();
    while (1) {
	mqtt_input(&client);
	mqtt_live(&client);
	k_sleep(K_MSEC(1000)); // Polling interva
    }
}
#endif

#if 0
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/net/net_if.h>
#include <zephyr/net/net_config.h>
#include <zephyr/net/wifi_mgmt.h>
#include <zephyr/net/socket.h>
#include <zephyr/net/mqtt.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>
#include <zephyr/drivers/uart.h>

#include <zephyr/net/conn_mgr_monitor.h>
LOG_MODULE_REGISTER(main_app, LOG_LEVEL_INF);

// Wi-Fi Configuration
#define WIFI_SSID CONFIG_WIFI_SSID
#define WIFI_PSK  CONFIG_WIFI_PSK

// MQTT Configuration
#define SERVER_ADDR    "192.168.219.110" // IP of the PC running Mosquitto
#define SERVER_PORT    1883
#define MQTT_CLIENTID  "pico2w_client"
// #define MQTT_TOPIC "temperature/topic"
#define MQTT_TOPIC_PUB "pico/temperature"
#define MQTT_TOPIC_SUB "pico/ledblink"
static struct mqtt_client client;
static uint8_t rx_buffer[1024];
static uint8_t tx_buffer[1024];
static struct sockaddr_storage broker;
static bool mqtt_connected = false;

// temperature sensor node
#define DIE_TEMP_ALIAS DT_ALIAS(dietemp0)
#define LED0_NODE      DT_ALIAS(led0)
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

static const struct device *die_temp_sensor = DEVICE_DT_GET(DIE_TEMP_ALIAS);
int id=1;
#define MAX_PAYLOAD_LEN 64
static const struct mqtt_topic subscribe_topic = {.topic =
    {
	.utf8 = MQTT_TOPIC_SUB,
	.size = strlen(MQTT_TOPIC_SUB),
    },
    .qos = MQTT_QOS_0_AT_MOST_ONCE};

static struct mqtt_subscription_list sub_list = {
    .list = (struct mqtt_topic *)&subscribe_topic, .list_count = 1, .message_id = 1};

static void mqtt_evt_handler(struct mqtt_client *const c, const struct mqtt_evt *evt)
{
    switch (evt->type) {
	case MQTT_EVT_CONNACK:
	    if (evt->result == 0) {
		mqtt_connected = true;
		LOG_INF("Connected to MQTT broker!");
		// Subscribe to LED control topic
		int rc = mqtt_subscribe(c, &sub_list);
		if (rc) {
		    LOG_ERR("Failed to subscribe: %d", rc);
		} else {
		    LOG_INF("Subscribed to topic: pico/ledblink");
		}
	    } else {
		LOG_ERR("MQTT connect failed: %d", evt->result);
	    }
	    break;
	case MQTT_EVT_DISCONNECT:
	    mqtt_connected = false;
	    LOG_INF("Disconnected from broker");
	    break;

	case MQTT_EVT_PUBLISH: {
				   const struct mqtt_publish_param *p = &evt->param.publish;
				   char msg[MAX_PAYLOAD_LEN + 1] = {0}; // Pre-allocate fixed buffer

				   int len = mqtt_read_publish_payload(
					   c, msg, MIN(p->message.payload.len, MAX_PAYLOAD_LEN));

				   if (len < 0) {
				       LOG_ERR("Failed to read payload: %d", len);
				       return;
				   }

				   msg[len] = '\0'; // Null-terminate the received string

				   LOG_INF("Pico2w_subscriber received message from Node.js: %s\n", msg);

				   if (strcmp(msg, "on") == 0) {
				       gpio_pin_set_dt(&led, 1);
				       LOG_INF("LED turned ON\n");
				   } else if (strcmp(msg, "off") == 0) {
				       gpio_pin_set_dt(&led, 0);
				       LOG_INF("LED turned OFF\n");
				   } else {
				       printk("Unknown command: %s\n", msg);
				   } 
				   break;
			       }

	case MQTT_EVT_SUBACK:
			       printk("Subscription acknowledged\n");
			       break;

	case MQTT_EVT_PUBACK:
	case MQTT_EVT_PUBREC:
	case MQTT_EVT_PUBREL:
	case MQTT_EVT_PUBCOMP:
	case MQTT_EVT_UNSUBACK:
	case MQTT_EVT_PINGRESP:
			       break;
	default:
			       break;
    }
}

static void prepare_broker(void)
{
    struct sockaddr_in *broker4 = (struct sockaddr_in *)&broker;
    broker4->sin_family = AF_INET;
    broker4->sin_port = htons(SERVER_PORT);
    inet_pton(AF_INET, SERVER_ADDR, &broker4->sin_addr);
}

static void mqtt_poll_loop_until_connected(void)
{
    int64_t start = k_uptime_get();
    const int64_t timeout = 5000; // 5 seconds

    while (!mqtt_connected && (k_uptime_get() - start < timeout)) {
	mqtt_input(&client);
	mqtt_live(&client);
	k_sleep(K_MSEC(100));
    }

    if (!mqtt_connected) {
	LOG_ERR("Timeout waiting for MQTT CONNACK");
    }
}

static void mqtt_connect_and_publish(void)
{
    prepare_broker();

    mqtt_client_init(&client);

    client.broker = &broker;
    client.evt_cb = mqtt_evt_handler;
    client.client_id.utf8 = (uint8_t *)MQTT_CLIENTID;
    client.client_id.size = strlen(MQTT_CLIENTID);
    client.protocol_version = MQTT_VERSION_3_1_1;
    client.rx_buf = rx_buffer;
    client.rx_buf_size = sizeof(rx_buffer);
    client.tx_buf = tx_buffer;
    client.tx_buf_size = sizeof(tx_buffer);
    client.transport.type = MQTT_TRANSPORT_NON_SECURE;

    int rc = mqtt_connect(&client);
    if (rc != 0) {
	LOG_ERR("mqtt_connect failed: %d", rc);
	return;
    }

    mqtt_poll_loop_until_connected();

    if (!mqtt_connected) {
	LOG_ERR("MQTT connection not established. Aborting publish.");
	return;
    }
    // get temperature sensor
    struct sensor_value val;
    char temp_buf[64];
    double temp;
    while (1) { // get tmperature
	int rc = sensor_sample_fetch(die_temp_sensor);
	if (rc) {
	    printk("Failed to fetch sample (%d)\n", rc);
	} else {
	    rc = sensor_channel_get(die_temp_sensor, SENSOR_CHAN_DIE_TEMP, &val);
	    if (rc) {
		printk("Failed to get data (%d)\n", rc);
	    } else {
		temp = sensor_value_to_double(&val);
		snprintf(temp_buf, sizeof(temp_buf),
			"CPU Die temperature[%s]: %.1f °C", die_temp_sensor->name,
			temp);
	    }
	}

	struct mqtt_publish_param pub_param = {
	    .message = {.topic = {.topic =
		{
		    .utf8 = (uint8_t *)MQTT_TOPIC_PUB,
		    .size = strlen(MQTT_TOPIC_PUB),
		},
		.qos = MQTT_QOS_0_AT_MOST_ONCE},
	    .payload = {.data = (uint8_t *)temp_buf,
		.len = strlen(temp_buf)}},
	    //.payload = {.data = (uint8_t *)MQTT_MESSAGE, .len =
	    // strlen(MQTT_MESSAGE)}},
	    .message_id = id++,
	    .dup_flag = 0,
	    .retain_flag = 0,
    };
    rc = mqtt_publish(&client, &pub_param);
    if (rc != 0) {
	LOG_ERR("mqtt_publish failed: %d", rc);
    } else {
	LOG_INF("Published: %s ", temp_buf);
	// LOG_INF("Published: %s ", MQTT_MESSAGE);
    }
    k_sleep(K_SECONDS(5));
}
k_sleep(K_SECONDS(5));

mqtt_disconnect(&client);
}

void main(void)
{
    int ret;
    // led connection

    if (!gpio_is_ready_dt(&led)) {
	return 0;
    }

    ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_LOW);
    if (ret < 0) {
	return 0;
    }

    const struct device *cdc_dev;

    // Enable USB CDC
    ret = usb_enable(NULL);
    if (ret != 0) {
	printk("USB enable failed: %d\n", ret);
	return;
    }

    cdc_dev = device_get_binding("CDC_ACM_0");
    if (!cdc_dev) {
	printk("CDC ACM device not found\n");
	return;
    }

    printk("Waiting for USB CDC terminal connection...\n");
    uint32_t dtr = 0;
    while (uart_line_ctrl_get(cdc_dev, UART_LINE_CTRL_DTR, &dtr) || !dtr) {
	k_sleep(K_MSEC(100));
    }
    printk("USB CDC Virtual COM Port Ready!\n");

    struct net_if *iface = net_if_get_default();
    LOG_INF("Connecting to Wi-Fi as STA...");

    struct wifi_connect_req_params wifi_params = {
	.ssid = WIFI_SSID,
	.ssid_length = strlen(WIFI_SSID),
	.psk = WIFI_PSK,
	.psk_length = strlen(WIFI_PSK),
	.channel = WIFI_CHANNEL_ANY,
	.security = WIFI_SECURITY_TYPE_PSK,
	.band = WIFI_FREQ_BAND_2_4_GHZ,
	.mfp = WIFI_MFP_OPTIONAL,
    };

    ret = net_mgmt(NET_REQUEST_WIFI_CONNECT, iface, &wifi_params, sizeof(wifi_params));
    if (ret != 0) {
	LOG_ERR("Wi-Fi connection failed: %d", ret);
	return;
    }

    LOG_INF("Connected to SSID: %s", WIFI_SSID);

    k_sleep(K_SECONDS(5)); // Wait for IP via DHCP

    // die temp sensor
    if (!device_is_ready(die_temp_sensor)) {
	printk("Die temperature sensor not ready!\n");
	return 1;
    }

    mqtt_connect_and_publish();

    //    mqtt_input(&client);   // Process incoming packets
    // mqtt_live(&client);    // Send keep-alive messages
    while (1) {
	mqtt_input(&client);
	mqtt_live(&client);

	k_sleep(K_MSEC(1000)); // Polling interva
    }
}
#endif


