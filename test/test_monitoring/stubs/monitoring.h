#pragma once
#include <stdbool.h>
typedef struct { float moisture_pct; bool valid; } sensor_reading_t;
typedef enum { EVENT_NONE, EVENT_INITIAL_REPORT, EVENT_ALERT_DRY, EVENT_ALERT_WET, EVENT_ALERT_FAULT, EVENT_RECOVERY } plant_event_type_t;
typedef struct { plant_event_type_t type; char message_reason[64]; } plant_event_t;
void monitor_init(void);
bool monitor_evaluate(const sensor_reading_t *, plant_event_t *);
void monitor_trigger_demo(void);
