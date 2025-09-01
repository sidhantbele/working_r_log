// #include <stdio.h>
// #include <stdarg.h>
// #include <string.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/task.h"
// #include "freertos/queue.h"
// #include "esp_log.h"
// #include "esp_http_client.h"

// #define WEBHOOK_URL "http://webhook.site/cf1043fd-9537-460e-9c10-f8baf3f2fd27"

// // ---- Tuning knobs ----
// #define LOG_QUEUE_SIZE      50
// #define LOG_LINE_MAX_LEN    256      // max single log line captured from ESP_LOGx
// #define JSON_BODY_MAX_LEN   (LOG_LINE_MAX_LEN * 2 + 32) // room for escaping + wrapper
// #define WEBHOOK_TASK_STACK  6144     // network I/O needs stack headroom
// #define WEBHOOK_TASK_PRIO   5

// static const char *TAG = "log_webhook";

// // Queue item with prebuilt JSON body (so vprintf stays lightweight)
// typedef struct {
//     char json[JSON_BODY_MAX_LEN];
//     int  len;
// } log_item_t;

// static QueueHandle_t     s_log_q = NULL;
// static vprintf_like_t    s_default_vprintf = NULL;
// static esp_http_client_handle_t s_client = NULL;

// // Minimal JSON string escaper: escapes ", \, and control chars (\n,\r,\t)
// static int json_escape(const char *in, char *out, size_t out_sz)
// {
//     size_t o = 0;
//     for (size_t i = 0; in[i] != '\0'; ++i) {
//         char c = in[i];
//         const char *esc = NULL;
//         switch (c) {
//             case '\"': esc = "\\\""; break;
//             case '\\': esc = "\\\\"; break;
//             case '\n': esc = "\\n";  break;
//             case '\r': esc = "\\r";  break;
//             case '\t': esc = "\\t";  break;
//             default:
//                 if ((unsigned char)c < 0x20) { // other control chars → skip or encode
//                     // Encode as \u00XX
//                     if (o + 6 >= out_sz) return -1;
//                     o += snprintf(out + o, out_sz - o, "\\u%04x", (unsigned char)c);
//                     continue;
//                 }
//                 // regular char
//                 if (o + 1 >= out_sz) return -1;
//                 out[o++] = c;
//                 continue;
//         }
//         size_t el = strlen(esc);
//         if (o + el >= out_sz) return -1;
//         memcpy(out + o, esc, el);
//         o += el;
//     }
//     if (o >= out_sz) return -1;
//     out[o] = '\0';
//     return (int)o;
// }

// // vprintf hook: format line, escape JSON, enqueue (non-blocking), then forward to UART
// static int json_log_vprintf(const char *fmt, va_list args)
// {
//     char line[LOG_LINE_MAX_LEN];

//     // We must duplicate args before using them
//     va_list copy;
//     va_copy(copy, args);
//     int len = vsnprintf(line, sizeof(line), fmt, copy);
//     va_end(copy);

//     if (len > 0 && s_log_q) {
//         // Build {"log":"<escaped>"}
//         char escaped[LOG_LINE_MAX_LEN * 2]; // worst-case expansion ~2x
//         int elen = json_escape(line, escaped, sizeof(escaped));
//         if (elen > 0) {
//             log_item_t item;
//             item.len = snprintf(item.json, sizeof(item.json), "{\"log\":\"%s\"}", escaped);
//             if (item.len > 0 && item.len < (int)sizeof(item.json)) {
//                 // Non-blocking enqueue; drop if queue is full to avoid stalls
//                 (void)xQueueSend(s_log_q, &item, 0);
//             }
//         }
//     }

//     // Always forward to original UART logger
//     if (s_default_vprintf) {
//         return s_default_vprintf(fmt, args);
//     }
//     return len;
// }

// // Dedicated task to POST logs
// static void log_webhook_task(void *arg)
// {
//     // Create one client and reuse (cheaper than init/cleanup per message)
//     esp_http_client_config_t cfg = {
//         .url = WEBHOOK_URL,
//         .timeout_ms = 3000,
//         .method = HTTP_METHOD_POST,
//     };
//     s_client = esp_http_client_init(&cfg);
//     if (s_client) {
//         esp_http_client_set_header(s_client, "Content-Type", "application/json");
//     }

//     log_item_t item;
//     for (;;) {
//         if (xQueueReceive(s_log_q, &item, portMAX_DELAY)) {
//             if (s_client) {
//                 esp_http_client_set_post_field(s_client, item.json, item.len);
//                 (void)esp_http_client_perform(s_client); // ignore errors; never log from here
//             }
//         }
//     }
// }

// void init_log_to_webhook(void)
// {
//     // Create queue first
//     s_log_q = xQueueCreate(LOG_QUEUE_SIZE, sizeof(log_item_t));

//     // Install our vprintf hook (returns previous UART printer)
//     s_default_vprintf = esp_log_set_vprintf(json_log_vprintf);

//     // Start sender task (separate stack so HTTP won’t blow main/logging stack)
//     xTaskCreate(log_webhook_task, "log_webhook_task", WEBHOOK_TASK_STACK, NULL, WEBHOOK_TASK_PRIO, NULL);

//     // Safe to log now (hook is installed, but sender runs separately; this won’t recurse)
//     ESP_LOGI(TAG, "Dual logging enabled: UART + webhook @ %s", WEBHOOK_URL);
// }



// log_webhook2.c
// log_webhook2.c
// #include <stdio.h>
// #include <stdarg.h>
// #include <string.h>
// #include <time.h>
// #include "freertos/FreeRTOS.h"
// #include "freertos/queue.h"
// #include "freertos/task.h"
// #include "esp_log.h"
// #include "esp_http_client.h"
// #include "cJSON.h"
// #include "esp_system.h"

// #define WEBHOOK_URL "http://webhook.site/c2cdb1c5-4af6-4b21-9408-dace6ff5bcfe" // replace with your webhook
// #define LOG_QUEUE_LEN 32      // queue depth
// #define LOG_MAX_SIZE 512      // max log message size

// typedef struct {
//     char *json_str;
// } log_item_t;

// static QueueHandle_t log_queue = NULL;

// // Convert ESP_LOG_LEVEL to string
// static const char* log_level_to_str(esp_log_level_t level) {
//     switch(level) {
//         case ESP_LOG_ERROR: return "ERROR";
//         case ESP_LOG_WARN:  return "WARN";
//         case ESP_LOG_INFO:  return "INFO";
//         case ESP_LOG_DEBUG: return "DEBUG";
//         case ESP_LOG_VERBOSE: return "VERBOSE";
//         default: return "UNKNOWN";
//     }
// }

// // Dedicated task to send logs to webhook
// static void log_webhook_task(void *arg)
// {
//     esp_http_client_config_t config = {
//         .url = WEBHOOK_URL,
//         .method = HTTP_METHOD_POST,
//         .timeout_ms = 3000,
//     };
//     esp_http_client_handle_t client = esp_http_client_init(&config);

//     while (1) {
//         log_item_t item;
//         if (xQueueReceive(log_queue, &item, portMAX_DELAY) == pdTRUE) {
//             if (item.json_str && client) {
//                 esp_http_client_set_post_field(client, item.json_str, strlen(item.json_str));
//                 esp_http_client_set_header(client, "Content-Type", "application/json");

//                 esp_err_t err = esp_http_client_perform(client);
//                 if (err != ESP_OK) {
//                     printf("Webhook POST failed: %s\n", esp_err_to_name(err));
//                 }

//                 free(item.json_str);
//             }
//         }
//     }
// }

// // Custom vprintf handler
// static int log_vprintf(const char *fmt, va_list args)
// {
//     char buf[LOG_MAX_SIZE];
//     int len = vsnprintf(buf, sizeof(buf), fmt, args);

//     if (len > 0 && log_queue) {
//         // Create JSON object
//         cJSON *root = cJSON_CreateObject();
//         if (root) {
//             // Try to parse level and tag from ESP log format if possible
//             // Format: "I (1234) TAG: message"
//             char level_char = buf[0]; // first char is level letter
//             esp_log_level_t level = ESP_LOG_INFO;
//             switch(level_char) {
//                 case 'E': level = ESP_LOG_ERROR; break;
//                 case 'W': level = ESP_LOG_WARN; break;
//                 case 'I': level = ESP_LOG_INFO; break;
//                 case 'D': level = ESP_LOG_DEBUG; break;
//                 case 'V': level = ESP_LOG_VERBOSE; break;
//             }

//             // Extract tag and message (simple parse)
//             const char *p = strchr(buf, ')'); // find end of timestamp
//             const char *tag_start = strchr(buf, ' '); // space after level
//             const char *msg_start = p ? p + 2 : buf;

//             char tag[32] = {0};
//             if (tag_start && p && (p - tag_start - 1) < sizeof(tag)) {
//                 strncpy(tag, tag_start + 1, p - tag_start - 1);
//                 tag[p - tag_start - 1] = 0;
//             }

//             cJSON_AddStringToObject(root, "tag", tag[0] ? tag : "UNKNOWN");
//             cJSON_AddStringToObject(root, "level", log_level_to_str(level));
//             cJSON_AddStringToObject(root, "message", msg_start);
//             cJSON_AddNumberToObject(root, "timestamp", (double)time(NULL));

//             char *json_str = cJSON_PrintUnformatted(root);
//             cJSON_Delete(root);

//             if (json_str) {
//                 log_item_t item = { .json_str = json_str };
//                 if (xQueueSend(log_queue, &item, 0) != pdTRUE) {
//                     free(json_str); // drop if queue full
//                 }
//             }
//         }
//     }

//     // Always print to UART
//     return vprintf(fmt, args);
// }

// // Initialize the log-to-webhook system
// void init_log_to_webhook(void)
// {
//     if (!log_queue) {
//         log_queue = xQueueCreate(LOG_QUEUE_LEN, sizeof(log_item_t));
//         if (log_queue) {
//             xTaskCreate(log_webhook_task, "log_webhook_task", 4096, NULL, tskIDLE_PRIORITY + 1, NULL);
//         }
//     }

//     // Override default ESP log vprintf
//     esp_log_set_vprintf(log_vprintf);

//     ESP_LOGI("log_webhook", "Webhook logger initialized");
// }




/*// this code is important for format json to post
// // log_webhook2.c
        #include <stdio.h>
        #include <stdarg.h>
        #include <string.h>
        #include <time.h>
        #include <stdlib.h>
        #include "freertos/FreeRTOS.h"
        #include "freertos/queue.h"
        #include "freertos/task.h"
        #include "esp_log.h"
        #include "esp_http_client.h"
        #include "cJSON.h"
        #include "esp_system.h"
    
             

        #define SERVER_URL "https://log.amset.in/logs" // replace with your webhook
        #define LOG_QUEUE_SIZE 32
        #define LOG_BUF_SIZE   256

        extern const uint8_t server_cert_pem_start[] asm("_binary_server_cert_pem_start");
        extern const uint8_t server_cert_pem_end[]   asm("_binary_server_cert_pem_end");

        typedef struct 
        {
            char *json_str;
        } log_item_t;

        static QueueHandle_t log_queue = NULL;

        // Task that posts logs asynchronously to the webhook
        static void log_webhook_task(void *arg)
        {
          esp_http_client_config_t config = {
             .url = SERVER_URL,
             .cert_pem = (const char *)server_cert_pem_start,   // << add this
             .timeout_ms = 3000,
};

            esp_http_client_handle_t client = esp_http_client_init(&config);

            while (1) {
                log_item_t item;
                if (xQueueReceive(log_queue, &item, portMAX_DELAY) == pdTRUE) {
                    if (item.json_str && client) 
                    {
                        esp_http_client_set_method(client, HTTP_METHOD_POST);
                        esp_http_client_set_header(client, "Content-Type", "application/json");
                        esp_http_client_set_post_field(client, item.json_str, strlen(item.json_str));

                        esp_err_t err = esp_http_client_perform(client);
                        if (err != ESP_OK) {
                            printf("Webhook POST failed: %s\n", esp_err_to_name(err));
                        }
                        free(item.json_str);
                    }
                }
            }
        }

        // // Custom vprintf handler
        static int log_vprintf(const char *fmt, va_list args)
        {
            char buf[LOG_BUF_SIZE];
            int len = vsnprintf(buf, sizeof(buf), fmt, args);

            if (len > 0)
            {
                // Parse ESP-IDF log format: I (12345) TAG: message
                const char *ptr = buf;
                char level_char = ptr[0];
                const char *level_str = "INFO";
                switch(level_char) 
                {
                    case 'E': level_str = "ERROR"; break;
                    case 'W': level_str = "WARN"; break;
                    case 'I': level_str = "INFO"; break;
                    case 'D': level_str = "DEBUG"; break;
                    case 'V': level_str = "VERBOSE"; break;
                }

                // Move past "I (12345) "
                ptr = strchr(ptr, ')');
                if (ptr) ptr += 2; // skip ") "

                // Extract tag
                char tag[32] = {0};
                const char *colon = strchr(ptr, ':');
                if (colon && (colon - ptr) < sizeof(tag)) {
                    strncpy(tag, ptr, colon - ptr);
                    tag[colon - ptr] = 0;
                } else {
                    strcpy(tag, "UNKNOWN");
                }

                // Message after colon+space
                const char *message = colon ? colon + 2 : ptr;

                // Build JSON
                cJSON *root = cJSON_CreateObject();
               

                char datetime[32];
                // strftime(datetime, sizeof(datetime), "%Y-%m-%d %H:%M:%S", &timeinfo);
                if (root) 
                {
                    cJSON_AddStringToObject(root, "deviceId", tag);
                    cJSON_AddStringToObject(root, "level", level_str);
                    cJSON_AddStringToObject(root, "message", message);
                    cJSON_AddNumberToObject(root, "timestamp", (double)null);
                  

                    char *json_str = cJSON_PrintUnformatted(root);
                    cJSON_Delete(root);

                     if (json_str && log_queue) 
                     {
                     // ✅ Only print when JSON is valid and queue exists
                        printf("[WEBHOOK_JSON] %s\n", json_str);

                        log_item_t item = { .json_str = json_str };
                        if (xQueueSend(log_queue, &item, 0) != pdTRUE) 
                        {
                        free(json_str); // drop log if queue is full
                         }
                    } 
                    else
                     {
                     free(json_str);
                    }

                } 
            }
        //  return vprintf(fmt, args);
         return len;
        
        }

            // Forward to original UART logger
            // return vprintf(fmt, args);
        

        // // Initialize webhook logging
        void init_log_to_webhook(void)
        {
            if (!log_queue) {
                log_queue = xQueueCreate(LOG_QUEUE_SIZE, sizeof(log_item_t));
                if (log_queue) {
                    xTaskCreate(log_webhook_task, "log_webhook_task", 4096, NULL, tskIDLE_PRIORITY + 1, NULL);
                }
            }

            // Override default vprintf
            esp_log_set_vprintf(log_vprintf);

            ESP_LOGI("log_webhook", "Webhook logger initialized");
        }*/



//this is working code of log on a server.............
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_http_client.h"
#include "cJSON.h"
#include "esp_system.h"

#define SERVER_URL "https://log.amset.in/logs" // replace with your webhook
#define LOG_QUEUE_SIZE 32
#define LOG_BUF_SIZE   256


extern const uint8_t server_cert_pem_start[] asm("_binary_server_cert_pem_start");
extern const uint8_t server_cert_pem_end[]   asm("_binary_server_cert_pem_end");

typedef struct {
    char *json_str;
} log_item_t;

static QueueHandle_t log_queue = NULL;

// Task that posts logs asynchronously to the server
static void log_webhook_task(void *arg)
{
    esp_http_client_config_t config = {
        .url = SERVER_URL,
        .cert_pem = (const char *)server_cert_pem_start,
        .timeout_ms = 3000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);

    while (1) {
        log_item_t item;
        if (xQueueReceive(log_queue, &item, portMAX_DELAY) == pdTRUE) {
            if (item.json_str && client) {
                esp_http_client_set_method(client, HTTP_METHOD_POST);
                esp_http_client_set_header(client, "Content-Type", "application/json");
                esp_http_client_set_post_field(client, item.json_str, strlen(item.json_str));

                esp_err_t err = esp_http_client_perform(client);
                if (err != ESP_OK) {
                    printf("Webhook POST failed: %s\n", esp_err_to_name(err));
                }
                free(item.json_str);
            }
        }
    }
}

// Custom vprintf handler
static int log_vprintf(const char *fmt, va_list args)
{
    char buf[LOG_BUF_SIZE];
    int len = vsnprintf(buf, sizeof(buf), fmt, args);

    if (len > 0) 
    {
        // First char of log line = log level
            char level_char = buf[0];
            const char *level_str = "ERROR";
        switch (level_char) 
        {
            case 'E': level_str = "ERROR"; break;
            case 'W': level_str = "WARN"; break;
            case 'I': level_str = "INFO"; break;
            case 'D': level_str = "DEBUG"; break;
            case 'V': level_str = "VERBOSE"; break;
        }

        // Skip to after the timestamp `I (12345) `
        const char *ptr = strchr(buf, ')');
        if (ptr) ptr += 2;

        // Extract tag
        char tag[32] = {0};
        const char *colon = strchr(ptr, ':');
        if (colon && (colon - ptr) < sizeof(tag)) {
            strncpy(tag, ptr, colon - ptr);
            tag[colon - ptr] = 0;
        } else {
            strcpy(tag, "UNKNOWN");
        }

        // Message after colon+space
        const char *message = colon ? colon + 2 : ptr;

        // Build JSON
        cJSON *root = cJSON_CreateObject();
        if (root) {
            cJSON_AddStringToObject(root, "deviceId", tag);
            cJSON_AddStringToObject(root, "level", level_str);
            cJSON_AddStringToObject(root, "message", message);

            time_t now;
            time(&now);
            struct tm timeinfo;
            localtime_r(&now, &timeinfo);

            char datetime[32];
            strftime(datetime, sizeof(datetime), "%Y-%m-%dT%H:%M:%S", &timeinfo);

            cJSON_AddStringToObject(root, "timestamp", datetime);

            char *json_str = cJSON_PrintUnformatted(root);
            cJSON_Delete(root);

            if (json_str && log_queue) 
            {
                log_item_t item = { .json_str = json_str };
                if (xQueueSend(log_queue, &item, 0) != pdTRUE) {
                    free(json_str); // drop log if queue full
                }
            } else {
                free(json_str);
            }
        }
    }

    return vprintf(fmt, args); // still print to UART
}


// Initialize webhook logging
void init_log_to_webhook(void)
{
    if (!log_queue) {
        log_queue = xQueueCreate(LOG_QUEUE_SIZE, sizeof(log_item_t));
        if (log_queue) {
            xTaskCreate(log_webhook_task, "log_webhook_task", 4096, NULL, tskIDLE_PRIORITY + 1, NULL);
        }
    }

    // Override default vprintf
    esp_log_set_vprintf(log_vprintf);

    ESP_LOGI("log_server", "server logger initialized");
}






/*// this is for changing level and printing actual message
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_http_client.h"
#include "cJSON.h"

#define SERVER_URL "https://yourserver.com/logs"   // <-- change to your server URL
#define LOG_QUEUE_SIZE 32
#define LOG_BUF_SIZE   256

typedef struct {
    char tag[32];
    char level[8];
    char message[LOG_BUF_SIZE];
    char timestamp[32];
} log_item_t;

static QueueHandle_t log_queue;
static const char *TAG = "log_webhook";

extern const uint8_t server_cert_pem_start[] asm("_binary_server_cert_pem_start");
extern const uint8_t server_cert_pem_end[]   asm("_binary_server_cert_pem_end");


// ---------- Get ISO 8601 timestamp ----------
static void get_timestamp(char *buf, size_t len) {
    time_t now;
    struct tm timeinfo;
    time(&now);
    gmtime_r(&now, &timeinfo);
    strftime(buf, len, "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
}

// ---------- HTTP POST ----------
static void post_log_to_server(log_item_t *item) {
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "deviceId", item->tag);
    cJSON_AddStringToObject(root, "level", item->level);
    cJSON_AddStringToObject(root, "message", item->message);
    cJSON_AddStringToObject(root, "timestamp", item->timestamp);

    char *json_str = cJSON_PrintUnformatted(root);

    esp_http_client_config_t config = {
        .url = SERVER_URL,
        .cert_pem = (const char *)server_cert_pem_start,
        .method = HTTP_METHOD_POST,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_http_client_set_header(client, "Content-Type", "application/json");
    esp_http_client_set_post_field(client, json_str, strlen(json_str));

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "Log sent: %s", json_str);
    } else {
        ESP_LOGE(TAG, "Failed to send log: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    cJSON_Delete(root);
    free(json_str);
}

// ---------- Worker Task ----------
static void log_webhook_task(void *arg) {
    log_item_t item;
    while (1) {
        if (xQueueReceive(log_queue, &item, portMAX_DELAY)) {
            post_log_to_server(&item);
        }
    }
}

// ---------- Replace default logger ----------
static int log_vprintf(const char *fmt, va_list args) {
    char buffer[LOG_BUF_SIZE];
    int len = vsnprintf(buffer, sizeof(buffer), fmt, args);

    if (len > 0) {
        log_item_t item;
        strncpy(item.tag, TAG, sizeof(item.tag) - 1);

        // detect level from message prefix (I, E, W, D)
        if (strstr(buffer, "E (")) {
            strcpy(item.level, "ERROR");
        } else if (strstr(buffer, "W (")) {
            strcpy(item.level, "WARN");
        } else if (strstr(buffer, "D (")) {
            strcpy(item.level, "DEBUG");
        } else {
            strcpy(item.level, "INFO");
        }

        strncpy(item.message, buffer, sizeof(item.message) - 1);
        get_timestamp(item.timestamp, sizeof(item.timestamp));

        // push to queue
        xQueueSend(log_queue, &item, 0);
    }
    return len;
}

// ---------- Init ----------
void init_log_to_webhook(void) {
    log_queue = xQueueCreate(LOG_QUEUE_SIZE, sizeof(log_item_t));
    if (log_queue == NULL) {

        ESP_LOGE(TAG, "Failed to create log queue");
        return;
    }
    xTaskCreate(log_webhook_task, "log_webhook_task", 4096, NULL, 5, NULL);
    esp_log_set_vprintf(log_vprintf);
}*/


