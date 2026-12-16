#include "telegram_mgr.h"
#include "../../config.h"
#include "notification_sync.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <stdio.h>

static const char *TAG = "telegram_mgr";
typedef struct { plant_event_t event; sensor_reading_t reading; } message_t;
static QueueHandle_t queue;

static bool telegram_send(const message_t *message)
{
    if (!notification_sync_acquire(pdMS_TO_TICKS(5000))) {
        ESP_LOGW(TAG, "Telegram connection lock timed out");
        return false;
    }

    char url[256], body[256], moisture[16];
    int u = snprintf(url, sizeof(url), "https://api.telegram.org/bot%s/sendMessage", SECRET_TG_BOT_TOKEN);
    int n = snprintf(body, sizeof(body),
        "{\"chat_id\":\"%s\",\"text\":\"Plant monitor: %s\\nTemperature: %.1f C\\nHumidity: %.1f%%\\nMoisture: %s\"}",
        SECRET_TG_CHAT_ID, message->event.message_reason, message->reading.temp_c,
        message->reading.rh_pct, sensors_moisture_text(&message->reading, moisture));
    bool sent = false;
    if (u > 0 && u < sizeof(url) && n > 0 && n < sizeof(body)) {
        esp_http_client_config_t config = {.url = url, .method = HTTP_METHOD_POST,
            .crt_bundle_attach = esp_crt_bundle_attach, .timeout_ms = 15000};
        esp_http_client_handle_t client = esp_http_client_init(&config);
        if (client) {
            esp_http_client_set_header(client, "Content-Type", "application/json");
            esp_http_client_set_post_field(client, body, n);
            esp_err_t err = esp_http_client_perform(client);
            int status = esp_http_client_get_status_code(client);
            ESP_LOGI(TAG, "Telegram result: %s, HTTP %d", esp_err_to_name(err), status);
            sent = err == ESP_OK && status == 200;
            esp_http_client_cleanup(client);
        }
    }
    notification_sync_release();
    return sent;
}

static void telegram_task(void *arg)
{
    (void)arg;
    message_t message;
    while (xQueueReceive(queue, &message, portMAX_DELAY) == pdTRUE) {
        bool sent = false;
        for (int attempt = 0; attempt < 3 && !sent; ++attempt) {
            if (attempt > 0) vTaskDelay(pdMS_TO_TICKS(2000U << (attempt - 1)));
            sent = telegram_send(&message);
        }
        if (!sent) ESP_LOGE(TAG, "Telegram delivery failed after 3 attempts");
    }
    vTaskDelete(NULL);
}

esp_err_t telegram_mgr_init(void)
{
    if (queue) return ESP_OK;
    queue = xQueueCreate(5, sizeof(message_t));
    if (!queue) return ESP_ERR_NO_MEM;
    if (xTaskCreate(telegram_task, "telegram", 8192, NULL, 3, NULL) != pdPASS) {
        vQueueDelete(queue);
        queue = NULL;
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

bool telegram_mgr_send_event(const plant_event_t *event, const sensor_reading_t *reading)
{
    if (!queue || !event || !reading) return false;
    message_t message = {.event = *event, .reading = *reading};
    return xQueueSend(queue, &message, 0) == pdTRUE;
}
