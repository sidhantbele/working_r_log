#ifndef MQTT_H
#define MQTT_H
#include "mqtt_client.h"
#include "freertos/semphr.h" // Include for SemaphoreHandle_t
extern esp_mqtt_client_handle_t client;
extern SemaphoreHandle_t fault_mutex;

extern int last_sent_minute;
extern volatile bool mqtt_connected;
void handle_mqtt_connected(void);
void handle_mqtt_disconnected(void);
void handle_mqtt_subscribed(esp_mqtt_event_handle_t event);
void handle_mqtt_data(esp_mqtt_event_handle_t event);
void handle_mqtt_error(esp_mqtt_event_handle_t event);
void mqtt_app_start(void);
void publish_data_to_cloud(void *pvParameters);
void mqtt_publish_task(void *pvParameters);
void fault_task(void *pvParameters);
void telemetry_publish(char *data);
void attribute_publish(char *data);
void publish_data(void *pvParameters);
void send_rpc_response(uint8_t cid, uint16_t request_id);
void handle_rpc_request(esp_mqtt_event_handle_t event);
/*void handle_mqtt_connected(void);
void handle_mqtt_disconnected(void);
void handle_mqtt_subscribed(esp_mqtt_event_handle_t event);
void handle_mqtt_data(esp_mqtt_event_handle_t event);
void handle_mqtt_error(esp_mqtt_event_handle_t event);*/


#endif // MQTT_H
