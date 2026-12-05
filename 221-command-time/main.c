#include <string.h>
#include "pico/stdlib.h"
#include "led.h"
#include "log.h"
#include "device.h"
#include "command.h"
#include "memory.h"
#include "clock.h"
#include "profiling.h"

#define LINE_SIZE 32

static char line[LINE_SIZE];
static uint line_length;
static bool line_overflow;


static void cmd_ping(void)
{
    puts("pong");
}

// При 125 МГц и примерно 500 тактах на член миллион членов займёт около 4 с.
const uint CALC_PI_TERMS = 1000000;
volatile double pi_result;

double calc_pi(uint terms)
{
    double sum = 0.0;
    double sign = 1.0;
    for (uint i = 0; i < terms; i++)
    {
        sum += sign / (2.0 * i + 1.0);
        sign = -sign;
    }
    return 4.0 * sum;
}

static void cmd_calc_pi(void)
{
    uint64_t start_us = time_us_64();
    pi_result = calc_pi(CALC_PI_TERMS);
    uint64_t spent_us = time_us_64() - start_us;
    printf("pi: %.8f\n", pi_result);
    printf("time: %llu ms\n", (unsigned long long)(spent_us / 1000));
}

static void cmd_main_time_exec(void)
{
    printf("iteration avg %.2f us, max %u us\n", profiling_avg_us(), (unsigned)profiling_max_us());
}

static void cmd_main_time_reset(void)
{
    profiling_reset_max();
    puts("max reset");
}

const struct command_t commands[] = {
    {"clk_sys_default", clk_sys_default},
    {"clk_sys_low", clk_sys_low},
    {"main_time_reset", cmd_main_time_reset},
    {"main_time_exec", cmd_main_time_exec},
    {"calc_pi", cmd_calc_pi},
    {"uptime", uptime},
    {"clk_info", clk_info},
    {"info", device_info},
    {"version", log_version},
    {"ping", cmd_ping},
    {"mem_info", mem_info},
    {"fw_info", fw_info},
    {"dev_info", dev_info},
    {"boot_info", boot_info},
};

const uint command_count = sizeof(commands) / sizeof(commands[0]);

void handle_command(const char *command)
{
    for (uint i = 0; i < command_count; i++)
    {
        if (strcmp(command, commands[i].name) == 0)
        {
            if (commands[i].handler != NULL)
            {
                commands[i].handler();
            }
            return;
        }
    }
    LOG_ERR("unknown command: %s\n", command);
}

void read_line(void)
{
    int symbol = getchar_timeout_us(0);
    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return;
    }

    if (symbol == '\r' || symbol == '\n')
    {
        if (line_length != 0)
        {
            putchar('\n');
            line[line_length] = '\0';
            if (line_overflow)
            {
                LOG_ERR("command too long\n");
            }
            else
            {
                LOG_DBG("got %s\n", line);
                handle_command(line);
            }
        }
        line_length = 0;
        line_overflow = false;
        return;
    }

    if (line_length + 1 < LINE_SIZE)
    {
        line[line_length++] = (char)symbol;
        putchar(symbol);
    }
    else
    {
        line_overflow = true;
    }
}


const uint BLINK_HALF_PERIOD_MS = 500;
static uint64_t last_toggle_us;

void blink(void)
{
    uint64_t now_us = time_us_64();
    if (now_us - last_toggle_us >= BLINK_HALF_PERIOD_MS * 1000)
    {
        last_toggle_us = now_us;
        led_toggle();
    }
}

int main(void)
{
    stdio_init_all();
    led_init();
    profiling_init();

    while (1)
    {
        profiling_iteration();
        blink();
        read_line();
    }
}
