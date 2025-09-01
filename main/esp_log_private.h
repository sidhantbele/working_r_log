#pragma once

#include "esp_log.h"
#include "esp_timer.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    const char      *tag;       /*!< Log tag */
    esp_log_level_t  level;     /*!< Log level */
    const char      *message;   /*!< Log message string */
    struct timeval   timestamp; /*!< Log timestamp */
} esp_log_data_t;

/**
 * @brief Type of log handler callback.
 */
typedef void (*esp_log_handler_t)(const esp_log_data_t *data, void *user_data);

/**
 * @brief Register a log handler
 *
 * @param handler   Callback
 * @param user_data Pointer passed to callback
 *
 * @return ESP_OK or error code
 */
esp_err_t esp_log_handler_register(esp_log_handler_t handler, void *user_data);

/**
 * @brief Unregister a log handler
 */
esp_err_t esp_log_handler_unregister(esp_log_handler_t handler);

#ifdef __cplusplus
}
#endif
