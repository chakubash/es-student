#include "api/api-commands.h"
#include "block-task/block-task.h"
#include "platform/platform.h"
#include "device/device.h"
#include "firmware.h"
#include "profiling/profiling.h"
#include "systime/systime.h"
#include "led-task/led-task.h"
#include "button-task/button-task.h"
#include "pi-task/pi-task.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

static bool parse_u32(const char *text, uint32_t *value)
{
    if (*text < '0' || *text > '9')
    {
        return false;
    }
    char *end;
    errno = 0;
    unsigned long parsed = strtoul(text, &end, 10);
    if (errno == ERANGE || *end != '\0' || parsed > UINT32_MAX)
    {
        return false;
    }
    *value = (uint32_t)parsed;
    return true;
}

static void cmd_info(const command_t *command)
{
    (void)command;
    device_info_t info;
    device_get_info(&info);
    printf("name: %s\n", FIRMWARE_NAME);
    printf("version: %s\n", FIRMWARE_VERSION);
    printf("project: %s\n", FIRMWARE_PROJECT);
    printf("repo: %s\n", FIRMWARE_REPO);
    printf("board: %s\n", info.board);
    printf("serial: %s\n", info.serial);
    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n",
           (unsigned)info.manufacturer, (unsigned)info.part, (unsigned)info.revision);
    printf("pico-sdk: %s\n", info.sdk_version);
}

static void cmd_uptime(const command_t *command)
{
    (void)command;
    printf("uptime: %llu ms\n", (unsigned long long)systime_ms());
}

static void print_led_state(void)
{
    static const char *const names[] = {"off", "on", "blink"};
    printf("led: %s, period %u ms\n", names[led_task_get_state()],
           (unsigned)led_task_get_period_ms());
}

static void cmd_led_period(const command_t *command)
{
    uint32_t period_ms;
    if (command->argc != 1 || !parse_u32(command->argv[0], &period_ms))
    {
        puts("error: usage led_period <period_ms>");
    }
    else if (!led_task_set_period_ms(period_ms))
    {
        puts("error: period_ms must be greater than 0");
    }
    else
    {
        print_led_state();
    }
}

static void cmd_led_enable(const command_t *command)
{
    (void)command;
    led_task_set_state(LED_STATE_ON);
    print_led_state();
}

static void cmd_led_disable(const command_t *command)
{
    (void)command;
    led_task_set_state(LED_STATE_OFF);
    print_led_state();
}

static void cmd_led_blink(const command_t *command)
{
    (void)command;
    led_task_set_state(LED_STATE_BLINK);
    print_led_state();
}

static void cmd_button(const command_t *command)
{
    (void)command;
    printf("button: %s, presses %u\n", button_task_is_pressed() ? "pressed" : "released",
           (unsigned)button_task_get_press_count());
}

static void cmd_pi_start(const command_t *command)
{
    uint32_t terms = 1000000;
    if (command->argc > 1 || (command->argc == 1 && !parse_u32(command->argv[0], &terms)))
    {
        puts("error: usage pi_start [terms]");
    }
    else if (terms == 0)
    {
        puts("error: terms must be greater than 0");
    }
    else if (!pi_task_start(terms))
    {
        puts("error: pi is busy");
    }
    else
    {
        printf("pi: started, %u terms\n", (unsigned)terms);
    }
}

static void cmd_pi(const command_t *command)
{
    (void)command;
    double value;
    uint64_t time_ms;
    if (pi_task_get_result(&value, &time_ms))
    {
        printf("pi: %.9f in %llu ms\n", value, (unsigned long long)time_ms);
    }
    else
    {
        puts(pi_task_state() == PI_RUNNING ? "pi: running" : "pi: not started");
    }
}

static void cmd_profiling(const command_t *command)
{
    (void)command;
#if PROFILING_ENABLED
    for (uint32_t id = 0; id < PROFILING_STOPWATCH_COUNT; id++)
    {
        profiling_result_t result;
        if (profiling_get(id, &result))
        {
            printf("%-10s count %-10u mean %.2f us  max %u us\n",
                   result.name, (unsigned)result.count, result.mean_us, (unsigned)result.max_us);
        }
    }
#else
    puts("profiling is disabled in this build");
#endif
}

static void cmd_profiling_reset(const command_t *command)
{
    (void)command;
    profiling_reset();
    puts("profiling reset");
}


static void cmd_get_voltage(const command_t *command)
{
    (void)command;

    if (platform_adc_busy())
    {
        puts("error: adc busy");
        return;
    }
    printf("voltage: %.3f V\n", platform_voltage_read());
}


static void cmd_get_temp(const command_t *command)
{
    (void)command;

    if (platform_adc_busy())
    {
        puts("error: adc busy");
        return;
    }
    printf("temp: %.1f C\n", platform_temp_read());
}


enum { TELEMETRY_DEFAULT_PERIOD_MS = 100 };

void api_print_telemetry(const telemetry_record_t *record)
{
    printf("tm: %llu %.3f %.1f\n", (unsigned long long)record->time_us,
           record->voltage_v, record->temp_c);
}

static void cmd_tm_start(const command_t *command)
{

    if (platform_adc_busy())
    {
        puts("error: adc busy");
        return;
    }
    uint32_t period_ms = TELEMETRY_DEFAULT_PERIOD_MS;
    if (command->argc > 1 || (command->argc == 1 && !parse_u32(command->argv[0], &period_ms)))
    {
        puts("error: usage tm_start [<period_ms>]");
    }
    else if (!telemetry_task_start(period_ms))
    {
        puts("error: period_ms must be at least 10");
    }
    else
    {
        printf("telemetry: started, period %u ms\n", (unsigned)telemetry_task_get_period_ms());
    }
}

static void cmd_tm_stop(const command_t *command)
{
    (void)command;
    telemetry_task_stop();
    puts("telemetry: stopped");
}


static void cmd_charge_on(const command_t *command)
{
    (void)command;
    platform_charge_set(true);
    puts("charge: on");
}

static void cmd_charge_off(const command_t *command)
{
    (void)command;
    platform_charge_set(false);
    puts("charge: off");
}


static void cmd_timer_blink_start(const command_t *command)
{
    uint32_t period_ms;
    if (command->argc != 1 || !parse_u32(command->argv[0], &period_ms))
    {
        puts("error: usage timer_blink_start <period_ms>");
        return;
    }
    if (!platform_blink_start(period_ms))
    {
        puts("error: period_ms must be 10..60000");
        return;
    }
    led_task_set_state(LED_STATE_OFF);
    printf("timer_blink: started, period %u ms\n", (unsigned)period_ms);
}

static void cmd_timer_blink_stop(const command_t *command)
{
    (void)command;
    printf("timer_blink: stopped, %u toggles\n", (unsigned)platform_blink_stop());
}


static void cmd_cap_start(const command_t *command)
{
    uint32_t count, period_us;
    if (command->argc != 2 || !parse_u32(command->argv[0], &count) ||
        !parse_u32(command->argv[1], &period_us))
    {
        puts("error: usage cap_start <N> <period_us>");
    }
    else if (count == 0 || count > PLATFORM_CAPTURE_MAX || period_us < 10)
    {
        puts("error: N must be 1..2000, period_us at least 10");
    }
    else if (telemetry_task_get_state() == TELEMETRY_STATE_RUN ||
             !platform_capture_start(count, period_us))
    {
        puts("error: adc busy");
    }
    else
    {
        printf("capture: started, %u samples, period %u us\n", (unsigned)count, (unsigned)period_us);
    }
}

static void cmd_cap_dump(const command_t *command)
{
    (void)command;
    if (!platform_capture_done())
    {
        puts(platform_adc_busy() ? "error: adc busy" : "error: no capture");
        return;
    }
    platform_capture_t capture;
    platform_capture_get(&capture);
    printf("capture: %u samples, period %u us, interval %u..%u us, handler %.1f %%\n",
           (unsigned)capture.count, (unsigned)capture.period_us, (unsigned)capture.min_interval_us,
           (unsigned)capture.max_interval_us, capture.handler_percent);
    for (uint32_t i = 0; i < capture.count; i++)
    {
        if (i % 16 == 0)
        {
            printf("cap:");
        }
        printf(" %u", (unsigned)capture.samples[i]);
        if (i % 16 == 15 || i + 1 == capture.count)
        {
            putchar('\n');
        }
    }
}


static void print_dma_cap(const uint16_t *samples, uint32_t count, uint32_t elapsed_us)
{
    uint16_t min = UINT16_MAX;
    uint16_t max = 0;
    uint32_t sum = 0;
    for (uint32_t i = 0; i < count; i++)
    {
        uint16_t sample = samples[i];
        if (sample < min)
        {
            min = sample;
        }
        if (sample > max)
        {
            max = sample;
        }
        sum += sample;
    }
    uint32_t expected = (uint64_t)count * 1000000 / PLATFORM_SAMPLE_RATE_HZ;
    printf("dma_cap: %u samples in %u us, expected %u us, min %u max %u mean %.1f\n",
           (unsigned)count, (unsigned)elapsed_us, (unsigned)expected,
           (unsigned)min, (unsigned)max, (double)sum / count);
}

static void cmd_dma_cap(const command_t *command)
{
    uint32_t count;
    if (command->argc != 1 || !parse_u32(command->argv[0], &count))
    {
        puts("error: usage dma_cap <N>");
    }
    else if (count == 0 || count > PLATFORM_BLOCK_MAX)
    {
        puts("error: N must be 1..8192");
    }
    else if (telemetry_task_get_state() == TELEMETRY_STATE_RUN || !block_task_start(count, print_dma_cap))
    {
        puts("error: adc busy");
    }
}


#define STREAM_BLINK_PERIOD_MS 250

void api_send_frame(const stream_header_t *header, const uint8_t *data, uint32_t bytes)
{
    platform_write(header, sizeof(*header));
    platform_write(data, bytes);
}

static void cmd_stream_start(const command_t *command)
{
    uint32_t bits = 16;
    if (command->argc > 1 || (command->argc == 1 && !parse_u32(command->argv[0], &bits)))
    {
        puts("error: usage stream_start [8|16]");
        return;
    }
    if (bits != 16)
    {
        puts("error: bits must be 16");
        return;
    }
    if (telemetry_task_get_state() == TELEMETRY_STATE_RUN || !stream_task_start((uint8_t)bits))
    {
        puts("error: adc busy");
        return;
    }
    led_task_set_state(LED_STATE_OFF);
    platform_blink_start(STREAM_BLINK_PERIOD_MS);
    printf("stream: started, %u Hz, %u bit\n", PLATFORM_SAMPLE_RATE_HZ, (unsigned)bits);
}

static void cmd_stream_stop(const command_t *command)
{
    (void)command;
    stream_task_stop();
    platform_blink_stop();
    printf("stream: stopped, %u frames, %u samples, %u overruns\n",
           (unsigned)stream_task_get_frames(), (unsigned)stream_task_get_samples(),
           (unsigned)stream_task_get_overruns());
}


static void cmd_generate_tone(const command_t *command)
{
    uint32_t freq;
    if (command->argc != 1 || !parse_u32(command->argv[0], &freq))
    {
        puts("error: usage generate_tone <Hz>");
    }
    else if (!platform_tone_set(freq))
    {
        puts("error: Hz must be 0 or 20..20000");
    }
    else if (freq == 0)
    {
        puts("tone: off");
    }
    else
    {
        printf("tone: %u Hz\n", (unsigned)freq);
    }
}


static void cmd_wdt_enable(const command_t *command)
{
    uint32_t timeout;
    if (command->argc != 1 || !parse_u32(command->argv[0], &timeout))
    {
        puts("error: usage wdt_enable <timeout_ms>");
    }
    else if (!platform_watchdog_enable(timeout))
    {
        puts("error: timeout_ms must be 1..8388");
    }
    else
    {
        printf("wdt: enabled, timeout %u ms\n", (unsigned)timeout);
    }
}

static void cmd_reset_reason(const command_t *command)
{
    (void)command;
    uint32_t restarts;
    bool watchdog = platform_watchdog_caused_reset(&restarts);
    printf("reset: %s, restarts %u\n", watchdog ? "watchdog" : "other", (unsigned)restarts);
}

static void cmd_hang(const command_t *command)
{
    (void)command;
    puts("hang: waiting for watchdog");
    while (1)
    {
    }
}

const api_command_t api_commands[] = {
    {"wdt_enable", "wdt_enable <timeout_ms>", cmd_wdt_enable},
    {"reset_reason", "cause of last reset", cmd_reset_reason},
    {"hang", "test watchdog reset", cmd_hang},
    {"generate_tone", "generate_tone <Hz>", cmd_generate_tone},
    {"stream_start", "stream_start [8|16]", cmd_stream_start},
    {"stream_stop", "stop audio stream", cmd_stream_stop},
    {"dma_cap", "dma_cap <N>", cmd_dma_cap},
    {"cap_start", "cap_start <N> <period_us>", cmd_cap_start},
    {"cap_dump", "summary and capture samples", cmd_cap_dump},
    {"timer_blink_start", "timer_blink_start <period_ms>", cmd_timer_blink_start},
    {"timer_blink_stop", "stop timer blink", cmd_timer_blink_stop},
    {"charge_on", "charge the RC circuit", cmd_charge_on},
    {"charge_off", "discharge the RC circuit", cmd_charge_off},
    {"tm_start", "tm_start [<period_ms>]", cmd_tm_start},
    {"tm_stop", "stop telemetry", cmd_tm_stop},
    {"get_temp", "chip temperature, degrees Celsius", cmd_get_temp},
    {"get_voltage", "voltage on GP26, ADC input 0", cmd_get_voltage},
    {"info", "device passport", cmd_info},
    {"uptime", "time since reset", cmd_uptime},
    {"led_enable", "turn LED on", cmd_led_enable},
    {"led_disable", "turn LED off", cmd_led_disable},
    {"led_blink", "start blinking", cmd_led_blink},
    {"led_period", "led_period <period_ms>", cmd_led_period},
    {"button", "button state and press count", cmd_button},
    {"pi_start", "pi_start [terms]", cmd_pi_start},
    {"pi", "show result or progress", cmd_pi},
    {"profiling", "show stopwatch results", cmd_profiling},
    {"profiling_reset", "reset stopwatches", cmd_profiling_reset},
};

const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);
