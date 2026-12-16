#pragma once
#include "monitoring.h"
#include "esp_err.h"
esp_err_t telegram_mgr_init(void);
bool telegram_mgr_send_event(const plant_event_t *event, const sensor_reading_t *reading);
