#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "esp_system.h"
#include "esp_partition.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "protocol_examples_common.h"
#include <time.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "mqtt_client.h"
#include "esp_tls.h"
#include "esp_ota_ops.h"
#include <sys/param.h>
#include <i2cdev.h>     // I2C device abstraction
#include <ds3231.h>     // RTC driver
#include "mqtt.h"
#include "modbus.h"
#include "wifi.h"
#include "cJSON.h"
#include "json.h"
#include "sd_card.h"
#include "rtc_ds3231.h"
#include "log_webhook.h"  
#include "esp_sntp.h"

static const char *TAG = "main";



/*void obtain_time(void)
{
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org"); // you can also use "time.google.com"
    sntp_init();

    // Wait for time to be set
    time_t now = 0;
    struct tm timeinfo = { 0 };
    int retry = 0;
    const int retry_count = 10;
    while (timeinfo.tm_year < (2016 - 1900) && ++retry < retry_count) {
        ESP_LOGI("NTP", "Waiting for system time to be set... (%d/%d)", retry, retry_count);
        vTaskDelay(2000 / portTICK_PERIOD_MS);
        time(&now);
        localtime_r(&now, &timeinfo);
    }
}*/


void obtain_time(void)
{
    sntp_setoperatingmode(SNTP_OPMODE_POLL);
    sntp_setservername(0, "pool.ntp.org"); // or "time.google.com"
    sntp_init();

    // Wait for time to be set
    time_t now = 0;
    struct tm timeinfo = { 0 };
    int retry = 0;
    const int retry_count = 10;
    while (timeinfo.tm_year < (2016 - 1900) && ++retry < retry_count) {
        ESP_LOGI("NTP", "Waiting for system time to be set... (%d/%d)", retry, retry_count);
        vTaskDelay(2000 / portTICK_PERIOD_MS);
        time(&now);
        localtime_r(&now, &timeinfo);
    }

    if (timeinfo.tm_year < (2016 - 1900)) {
        ESP_LOGE("NTP", "Failed to get time from NTP");
        return;
    }

    // ✅ Configure timezone for IST (UTC+5:30)
    setenv("TZ", "IST-5:30", 1);
    tzset();

    // Print the obtained IST time
    char strftime_buf[64];
    localtime_r(&now, &timeinfo);
    strftime(strftime_buf, sizeof(strftime_buf), "%c", &timeinfo);
    ESP_LOGI("NTP", "Current IST time: %s", strftime_buf);
}



void app_main(void)
{
    ESP_LOGI(TAG, "[APP] Startup..");
    ESP_LOGI(TAG, "[APP] Free memory: %" PRIu32 " bytes", esp_get_free_heap_size());
    ESP_LOGI(TAG, "[APP] IDF version: %s", esp_get_idf_version());

    // --- NVS Initialization (Must be before anything that uses NVS) ---
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

  
    wifi_init_sta("KCP", "123456789");
    obtain_time();
    // setClock();

    // Wait until Wi-Fi is connected
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                                           WIFI_CONNECTED_BIT,
                                           pdFALSE,
                                           pdTRUE,
                                           portMAX_DELAY);

    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI("app_main", "Wi-Fi connected, starting server loging...");
        init_log_to_webhook();   // Start sending ESP_LOGx output to webhook.site
        // log_web_file_init();         // this is for sending logs as a file   
        // enqueue_log("SENSOR", "INFO", "Temperature read OK", 1724328000);
    }

    // --- Log levels ---
    esp_log_level_set("*", ESP_LOG_INFO);
    esp_log_level_set("esp-tls", ESP_LOG_VERBOSE);
    esp_log_level_set("mqtt_client", ESP_LOG_VERBOSE);
    esp_log_level_set("mqtt_example", ESP_LOG_VERBOSE);
    esp_log_level_set("transport_base", ESP_LOG_VERBOSE);
    esp_log_level_set("transport", ESP_LOG_VERBOSE);
    esp_log_level_set("outbox", ESP_LOG_VERBOSE);
    esp_log_level_set("wifi", ESP_LOG_ERROR);
    esp_log_level_set("MB_CONTROLLER_MASTER", ESP_LOG_DEBUG);
    esp_log_level_set("MB_PORT_COMM_MASTER", ESP_LOG_DEBUG);

    // --- Application init ---
    init_arrays();                                // Initialize telemetry/param data
    ESP_ERROR_CHECK(master_init());              // Modbus init
   ESP_LOGI(TAG, "Starting Wi-Fi example...");

   
    fault_mutex = xSemaphoreCreateMutex();
    if (fault_mutex == NULL) 
    {
    ESP_LOGE("APP", "Failed to create fault_mutex!");
    }


    // --- Tasks ---
    xTaskCreate(publish_data, "publish_data", 7168, NULL, 7, NULL);
    xTaskCreate(fault_task, "FaultCheckTask", 4096, NULL, 1, NULL);
}
