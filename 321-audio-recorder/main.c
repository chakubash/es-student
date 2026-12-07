#include "stream-task/stream-task.h"
#include "block-task/block-task.h"
#include "api/api.h"
#include "firmware.h"
#include "logging/log.h"
#include "platform/platform.h"
#include "profiling/profiling.h"
#include "led-task/led-task.h"
#include "button-task/button-task.h"
#include "pi-task/pi-task.h"

#include "stopwatches.h"

int main(void)
{
    platform_init();
    stdio_text_protocol_init();
    led_task_init();
    telemetry_task_init(api_print_telemetry);
    button_task_init(led_task_next_state);
    LOG_INF("%s %s\n", FIRMWARE_NAME, FIRMWARE_VERSION);
    stream_task_init(api_send_frame);
    profiling_stopwatch_init(STOPWATCH_STREAM, "stream");
    profiling_stopwatch_init(STOPWATCH_LOOP, "loop");
    profiling_stopwatch_init(STOPWATCH_COMMAND, "command");
    profiling_stopwatch_init(STOPWATCH_LED, "led");
    profiling_stopwatch_init(STOPWATCH_BUTTON, "button");
    profiling_stopwatch_init(STOPWATCH_PI, "pi");
    profiling_stopwatch_init(STOPWATCH_TELEMETRY, "telemetry");

    while (1)
    {
        profiling_start(STOPWATCH_LOOP);

        profiling_start(STOPWATCH_COMMAND);
        const command_t *command = stdio_text_protocol_handle();
        if (command != NULL)
        {
            api_handle(command);
        }
        profiling_stop(STOPWATCH_COMMAND);

        profiling_start(STOPWATCH_LED);
        led_task_handle();
        profiling_stop(STOPWATCH_LED);

        profiling_start(STOPWATCH_BUTTON);
        button_task_handle();
        profiling_stop(STOPWATCH_BUTTON);

        profiling_start(STOPWATCH_PI);
        pi_task_handle();
        profiling_stop(STOPWATCH_PI);

        profiling_start(STOPWATCH_TELEMETRY);
        telemetry_task_handle();
        profiling_stop(STOPWATCH_TELEMETRY);

        block_task_handle();

        profiling_start(STOPWATCH_STREAM);
        stream_task_handle();
        profiling_stop(STOPWATCH_STREAM);

        profiling_stop(STOPWATCH_LOOP);
        platform_watchdog_feed();
    }
}
