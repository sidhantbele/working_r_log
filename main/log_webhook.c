// #include <stdio.h>
// #include <stdarg.h>
// #include <string.h>
// #include <time.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/queue.h"
// #include "esp_log.h"
// #include "esp_http_client.h"
// #include "cJSON.h"

// #define WEBHOOK_URL "http://webhook.site/dd2b3dda-1727-4a21-b062-9785b5c8c772"

// static const char *TAG = "log_webhook";
// static QueueHandle_t log_queue;

// /* Log message structure */
// typedef struct {
//     char tag[32];
//     char level;
//     char msg[192];
//     time_t timestamp;
// } log_msg_t;

// /* Custom log formatter */
// static int log_vprintf(const char *fmt, va_list args)
// {
//     char buf[192];
//     int len = vsnprintf(buf, sizeof(buf), fmt, args);

//     if (len > 0 && log_queue) {
//         log_msg_t log;
//         strncpy(log.msg, buf, sizeof(log.msg) - 1);
//         log.msg[sizeof(log.msg) - 1] = '\0';
//         log.timestamp = time(NULL);
//         xQueueSend(log_queue, &log, 0);
//     }
//     return len;
// }

// // /* Task: send logs in JSON format */
// static void log_task(void *pv)
// {
//     log_msg_t log;
//     while (1) {
//         if (xQueueReceive(log_queue, &log, portMAX_DELAY)) {
//             // Build JSON
//             cJSON *root = cJSON_CreateObject();
//             cJSON_AddStringToObject(root, "tag", log.tag);
//             char lvl[2] = {log.level, '\0'};
//             cJSON_AddStringToObject(root, "level", lvl);
//             cJSON_AddStringToObject(root, "message", log.msg);
//             cJSON_AddNumberToObject(root, "timestamp", log.timestamp);

//             char *json_str = cJSON_PrintUnformatted(root);
//             cJSON_Delete(root);

//             if (json_str) {
//                 esp_http_client_config_t config = {
//                     .url = WEBHOOK_URL,
//                     .method = HTTP_METHOD_POST,
//                 };
//                 esp_http_client_handle_t client = esp_http_client_init(&config);

//                 esp_http_client_set_header(client, "Content-Type", "application/json");
//                 esp_http_client_set_post_field(client, json_str, strlen(json_str));

//                 esp_err_t err = esp_http_client_perform(client);
//                 if (err == ESP_OK) {
//                     ESP_LOGI(TAG, "Sent log JSON: %s", json_str);
//                 } else {
//                     ESP_LOGE(TAG, "HTTP POST failed: %s", esp_err_to_name(err));
//                 }
//                 esp_http_client_cleanup(client);
//                 free(json_str);
//             }
//         }
//     }
// }

// void init_log_to_webhook(void)
// {
//     log_queue = xQueueCreate(20, sizeof(log_msg_t));
//     if (log_queue == NULL) {
//         ESP_LOGE(TAG, "Failed to create log queue");
//         return;
//     }
//     esp_log_set_vprintf(log_vprintf);
//     xTaskCreate(log_task, "log_task", 6144, NULL, 5, NULL);
// }
