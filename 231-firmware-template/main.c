#include "api/api.h"
#include "firmware.h"
#include "logging/log.h"
#include "platform/platform.h"
#include "profiling/profiling.h"
#include "systime/systime.h"

static void blink(void)
{
    static uint64_t last_us;
    static bool on;
    if (systime_period_elapsed(&last_us, 500000))
    {
        on = !on;
        platform_led_set(on);
    }
}

int main(void)
{
    platform_init();
    stdio_text_protocol_init();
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
        blink();
    }
}
