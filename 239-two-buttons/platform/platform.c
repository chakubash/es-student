#include "platform/platform.h"
#include "pico/stdlib.h"

enum { LED_PIN = 25 };
static const uint button_pins[] = {15, 14};

void platform_init(void)
{
    stdio_init_all();
    gpio_init(LED_PIN);
    gpio_put(LED_PIN, false);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    for (platform_button_t id = 0; id < PLATFORM_BUTTON_COUNT; id++)
    {
        const uint pin = button_pins[id];
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
    }
}

void platform_led_set(bool on)
{
    gpio_put(LED_PIN, on);
}

bool platform_button_read(platform_button_t id)
{
    return !gpio_get(button_pins[id]);
}
