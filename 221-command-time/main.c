#include <string.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "led.h"
#include "log.h"
#include "device.h"
#include "command.h"
#include "memory.h"
#include "clock.h"

const uint BUTTON_PIN = 15;
const uint DEBOUNCE_MS = 20;

bool get_button_debounce(uint pin)
{
    bool state = gpio_get(pin);
    sleep_ms(DEBOUNCE_MS);
    return state && gpio_get(pin);
}


#define LINE_SIZE 32

static char line[LINE_SIZE];
static uint line_length;
static bool line_overflow;


static void cmd_enable(void)
{
    led_set(true);
    LOG_INF("led on\n");
}

static void cmd_disable(void)
{
    led_set(false);
    LOG_INF("led off\n");
}

static void cmd_ping(void)
{
    puts("pong");
}

const struct command_t commands[] = {
    {"clk_info", clk_info},
    {"enable", cmd_enable},
    {"disable", cmd_disable},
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

int main(void)
{
    stdio_init_all();
    led_init();

    gpio_init(BUTTON_PIN);
    gpio_set_dir(BUTTON_PIN, GPIO_IN);
    gpio_pull_up(BUTTON_PIN);
    bool previous = false;

    while (1)
    {
        bool current = get_button_debounce(BUTTON_PIN);
        if (previous && !current)
        {
            led_toggle();
            LOG_INF("led %s\n", led_is_on() ? "on" : "off");
        }
        previous = current;

        read_line();
    }
}
