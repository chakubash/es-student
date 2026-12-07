#include "button-task/button-task.h"
#include "platform/platform.h"
#include "systime/systime.h"

#include <stddef.h>

enum { BUTTON_DEBOUNCE_MS = 20 };

typedef enum
{
    BUTTON_RELEASED,
    BUTTON_PRESS_FILTER,
    BUTTON_PRESSED,
    BUTTON_RELEASE_FILTER
} button_state_t;

typedef struct
{
    button_state_t state;
    uint64_t changed_ms;
    uint32_t press_count;
    button_task_callback_t on_press;
} button_t;

static button_t button;

void button_task_init(button_task_callback_t on_press)
{
    button = (button_t){.on_press = on_press};
}

static void update_button(button_t *button, bool pressed, uint64_t now_ms)
{
    switch (button->state)
    {
    case BUTTON_RELEASED:
        if (pressed)
        {
            button->changed_ms = now_ms;
            button->state = BUTTON_PRESS_FILTER;
        }
        break;
    case BUTTON_PRESS_FILTER:
        if (!pressed)
        {
            button->state = BUTTON_RELEASED;
        }
        else if (now_ms - button->changed_ms >= BUTTON_DEBOUNCE_MS)
        {
            button->state = BUTTON_PRESSED;
            button->press_count++;
            if (button->on_press != NULL)
            {
                button->on_press();
            }
        }
        break;
    case BUTTON_PRESSED:
        if (!pressed)
        {
            button->changed_ms = now_ms;
            button->state = BUTTON_RELEASE_FILTER;
        }
        break;
    case BUTTON_RELEASE_FILTER:
        if (pressed)
        {
            button->state = BUTTON_PRESSED;
        }
        else if (now_ms - button->changed_ms >= BUTTON_DEBOUNCE_MS)
        {
            button->state = BUTTON_RELEASED;
        }
        break;
    }
}

void button_task_handle(void)
{
    update_button(&button, platform_button_read(), systime_ms());
}

bool button_task_is_pressed(void)
{
    return button.state == BUTTON_PRESSED || button.state == BUTTON_RELEASE_FILTER;
}

uint32_t button_task_get_press_count(void)
{
    return button.press_count;
}
