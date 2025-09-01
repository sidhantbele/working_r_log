// #include <stdio.h>
// #include <string.h>
// #include <stdlib.h>
// #include <inttypes.h>
// #include <stdarg.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/queue.h"
// #include "esp_log.h"
// #include "esp_http_client.h"
// #include "log_webhook.h"

// #define TAG "log_web_file"
// #define SERVER_URL "https://log.amset.in/logs"   // <-- replace with your server URL
// #define MAX_LOG_QUEUE 20
// #define UPLOAD_INTERVAL_MS 5000

// extern const uint8_t log_amset_in_pem_start[] asm("_binary_log_amset_in_pem_start");
// extern const uint8_t log_amset_in_pem_end[]   asm("_binary_log_amset_in_pem_end");


// // Static buffers
// static char body[8192];     // Holds JSON array of logs
// static char json_buf[2048]; // Used for multipart headers/footers

// typedef struct {
//     char tag[32];
//     char level[16];
//     char message[128];
//     uint32_t ts;
// } log_entry_t;

// static QueueHandle_t log_queue = NULL;

// static char response_buffer[2048]; // Buffer to accumulate response
// static size_t response_length = 0;  // Current length of accumulated response

// static esp_err_t _http_event_handler(esp_http_client_event_t *evt) {
//     switch (evt->event_id) {
//         case HTTP_EVENT_ERROR:
//             ESP_LOGE(TAG, "HTTP_EVENT_ERROR");
//             response_length = 0; // Reset buffer on error
//             break;
            
//         case HTTP_EVENT_ON_CONNECTED:
//             ESP_LOGI(TAG, "HTTP_EVENT_ON_CONNECT");
//             response_length = 0; // Reset buffer on new connection
//             break;
            
//         case HTTP_EVENT_HEADERS_SENT:
//             ESP_LOGI(TAG, "HTTP_EVENT_HEADERS_SENT");
//             break;
            
//         case HTTP_EVENT_ON_HEADER:
//             ESP_LOGI(TAG, "HTTP_EVENT_ON_HEADER: %s: %s", evt->header_key, evt->header_value);
//             break;
            
//         case HTTP_EVENT_ON_DATA:
//             ESP_LOGI(TAG, "HTTP_EVENT_ON_DATA, len=%d", evt->data_len);
            
//             // Accumulate data if there's space in buffer
//             if (response_length + evt->data_len < sizeof(response_buffer)) {
//                 memcpy(response_buffer + response_length, evt->data, evt->data_len);
//                 response_length += evt->data_len;
//             } else {
//                 ESP_LOGW(TAG, "Response buffer overflow, truncating data");
//             }
//             break;
            
//         case HTTP_EVENT_ON_FINISH:
//             ESP_LOGI(TAG, "HTTP_EVENT_ON_FINISH");
            
//             // Log complete response if we have data
//             if (response_length > 0) {
//                 ESP_LOGI(TAG, "COMPLETE RESPONSE (%d bytes):", response_length);
//                 ESP_LOGI(TAG, "%.*s", response_length, response_buffer);
                
//                 // For binary data or very long responses, you might want hex output:
//                 // ESP_LOG_BUFFER_HEXDUMP(TAG, response_buffer, response_length, ESP_LOG_INFO);
//             }
//             response_length = 0; // Reset for next request
//             break;
            
//         case HTTP_EVENT_DISCONNECTED:
//             ESP_LOGI(TAG, "HTTP_EVENT_DISCONNECTED");
            
//             break;
            
//         default:
//             ESP_LOGI(TAG, "Unhandled event: %d", evt->event_id);
//             break;
//     }
//     return ESP_OK;
// }

// // ===== log uploader task =====
// static void log_uploader_task(void *pv)
//  {
//     log_entry_t batch[MAX_LOG_QUEUE];

//     while (1) {
//         int count = 0;
//         while (count < MAX_LOG_QUEUE &&
//                xQueueReceive(log_queue, &batch[count], pdMS_TO_TICKS(1000))) {
//             count++;
//         }

//         if (count > 0) {
//             // --- Build JSON array ---
//             int offset = 0;
//             offset += snprintf(body + offset, sizeof(body) - offset, "[");
//             for (int i = 0; i < count; i++) {
//                 offset += snprintf(body + offset, sizeof(body) - offset,
//                                    "{\"deviceId\":\"%s\",\"level\":\"%s\",\"msg\":\"%s\",\"ts\":%" PRIu32 "}%s",
//                                    batch[i].tag, batch[i].level, batch[i].message, batch[i].ts,
//                                    (i < count - 1) ? "," : "");
//             }
//             offset += snprintf(body + offset, sizeof(body) - offset, "]");
//             size_t json_len = strlen(body);

//             // --- Build multipart/form-data payload ---
//             const char *boundary = "----ESP32Boundary";
//             int header_len = snprintf(json_buf, sizeof(json_buf),
//                 "--%s\r\n"
//                 "Content-Disposition: form-data; name=\"file\"; filename=\"logs.json\"\r\n"
//                 "Content-Type: application/json\r\n\r\n",
//                 boundary);

//             int footer_len = snprintf(json_buf + header_len, sizeof(json_buf) - header_len,
//                 "\r\n--%s--\r\n", boundary);

//             int total_len = header_len + json_len + footer_len;
//             char *payload = malloc(total_len + 1);
//             if (!payload) {
//                 ESP_LOGE(TAG, "malloc failed");
//                 continue;
//             }

//             memcpy(payload, json_buf, header_len);
//             memcpy(payload + header_len, body, json_len);
//             memcpy(payload + header_len + json_len, json_buf + header_len, footer_len);
//             payload[total_len] = '\0';

//             // --- HTTP POST ---
//             esp_http_client_config_t config = {
//                 .url = SERVER_URL,
//                 .event_handler = _http_event_handler,
//                 .cert_pem = (const char *)log_amset_in_pem_start,   // ✅ Root CA cert
//                 .transport_type = HTTP_TRANSPORT_OVER_SSL,          // ✅ Force TLS
//             };

//             esp_http_client_handle_t client = esp_http_client_init(&config);
//             if (client == NULL) {
//                 ESP_LOGE(TAG, "Failed to init http client");
//                 free(payload);
//                 continue;
//             }

//             esp_http_client_set_method(client, HTTP_METHOD_POST);

//             char content_type[64];
//             snprintf(content_type, sizeof(content_type),
//                      "multipart/form-data; boundary=%s", boundary);
//             esp_http_client_set_header(client, "Content-Type", content_type);

//             esp_http_client_set_post_field(client, payload, total_len);

//             esp_err_t err = esp_http_client_perform(client);
//             if (err == ESP_OK) {
//                 ESP_LOGI(TAG, "Uploaded %d logs as logs.json, status=%d",
//                          count,
//                          esp_http_client_get_status_code(client));
//             } else {
//                 ESP_LOGE(TAG, "Upload failed: %s", esp_err_to_name(err));
//             }

//             esp_http_client_cleanup(client);
//             free(payload);
//         }

//         vTaskDelay(pdMS_TO_TICKS(UPLOAD_INTERVAL_MS));
//     }
// }


// // ===== Public API (custom vprintf hook) =====
// static int log_web_vprintf(const char *fmt, va_list args) {
//     char buf[256];
//     int len = vsnprintf(buf, sizeof(buf), fmt, args);
//     if (len > 0) {
//         log_entry_t entry;
//         strncpy(entry.tag, "ESP_LOG", sizeof(entry.tag) - 1);
//         entry.tag[sizeof(entry.tag) - 1] = '\0';
//         strncpy(entry.level, "INFO", sizeof(entry.level) - 1);  // Could parse severity if needed
//         entry.level[sizeof(entry.level) - 1] = '\0';
//         strncpy(entry.message, buf, sizeof(entry.message) - 1);
//         entry.message[sizeof(entry.message) - 1] = '\0';
//         entry.ts = (uint32_t)xTaskGetTickCount();
//         if (log_queue) {
//             xQueueSend(log_queue, &entry, 0);
//         }
//     }
//     // Still print to UART
//     return vprintf(fmt, args);
// }

// // ===== Init =====
// void log_web_file_init(void) {
//     log_queue = xQueueCreate(MAX_LOG_QUEUE, sizeof(log_entry_t));
//     if (!log_queue) {
//         ESP_LOGE(TAG, "Failed to create log queue");
//         return;
//     }
//     xTaskCreate(log_uploader_task, "log_uploader_task", 8192, NULL, 5, NULL);

//     // Hook ESP logging system
//     esp_log_set_vprintf(log_web_vprintf);
// }
