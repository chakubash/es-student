#include "api/api.h"
#include "firmware.h"
#include "logging/log.h"
#include "platform/platform.h"
#include "profiling/profiling.h"
#include "led-task/led-task.h"

int main(void)
{
    platform_init();
    stdio_text_protocol_init();
    led_task_init();
    LOG_INF("%s %s\n", DEVICE_NAME, FIRMWARE_VERSION);
    profiling_init();

    while (1)
    {
        profiling_iteration();
        const command_t *command = stdio_text_protocol_handle();
        if (command != NULL)
        {
            api_handle(command);
        }
        led_task_handle();
    }
}
