#include <string.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "led.h"
#include "log.h"
#include "device.h"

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

void handle_command(const char *command)
{
    if (strcmp(command, "enable") == 0)
    {
        led_set(true);
        LOG_INF("led on\n");
    }
    else if (strcmp(command, "disable") == 0)
    {
        led_set(false);
        LOG_INF("led off\n");
    }
    else if (strcmp(command, "info") == 0)
    {
        device_info();
    }
    else if (strcmp(command, "version") == 0)
    {
        log_version();
    }
    else
    {
        LOG_ERR("unknown command: %s\n", command);
    }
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
