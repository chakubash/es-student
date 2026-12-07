#include "telemetry-task/telemetry-task.h"
#include "platform/platform.h"
#include "systime/systime.h"

enum { TELEMETRY_MIN_PERIOD_MS = 10 };
static telemetry_state_t state;
static uint64_t last_us;
static uint32_t period_ms;
static telemetry_task_callback_t report;

void telemetry_task_init(telemetry_task_callback_t on_record)
{
    report = on_record;
    state = TELEMETRY_STATE_IDLE;
}

bool telemetry_task_start(uint32_t new_period_ms)
{
    if (new_period_ms < TELEMETRY_MIN_PERIOD_MS)
    {
        return false;
    }
    period_ms = new_period_ms;
    last_us = systime_us();
    state = TELEMETRY_STATE_RUN;
    return true;
}

void telemetry_task_stop(void)
{
    state = TELEMETRY_STATE_IDLE;
}

void telemetry_task_handle(void)
{
    if (state == TELEMETRY_STATE_RUN && systime_period_elapsed(&last_us, (uint64_t)period_ms * 1000u))
    {
        telemetry_record_t record = {
            .time_us = systime_us(),
            .voltage_v = platform_voltage_read(),
            .temp_c = platform_temp_read(),
        };
        report(&record);
    }
}

telemetry_state_t telemetry_task_get_state(void)
{
    return state;
}

uint32_t telemetry_task_get_period_ms(void)
{
    return period_ms;
}
