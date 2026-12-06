#include "button-task/button-task.h"
#include "platform/platform.h"
#include "systime/systime.h"

#include <stddef.h>

enum { BUTTON_DEBOUNCE_MS = 20, LONG_PRESS_MS = 1000 };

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
    uint64_t pressed_ms;
    bool long_reported;
    button_task_callback_t on_press;
    button_task_callback_t on_long_press;
} button_t;

static button_t buttons[PLATFORM_BUTTON_COUNT];

void button_task_init(platform_button_t id, button_task_callback_t on_press,
                      button_task_callback_t on_long_press)
{
    buttons[id] = (button_t){.on_press = on_press, .on_long_press = on_long_press};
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
            button->pressed_ms = now_ms;
            button->long_reported = false;
            if (button->on_long_press == NULL && button->on_press != NULL)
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
        else if (button->on_long_press != NULL && !button->long_reported &&
                 now_ms - button->pressed_ms >= LONG_PRESS_MS)
        {
            button->long_reported = true;
            button->on_long_press();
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
            if (button->on_long_press != NULL && !button->long_reported && button->on_press != NULL)
            {
                button->on_press();
            }
        }
        break;
    }
}

void button_task_handle(void)
{
    uint64_t now_ms = systime_ms();
    for (platform_button_t id = 0; id < PLATFORM_BUTTON_COUNT; id++)
    {
        update_button(&buttons[id], platform_button_read(id), now_ms);
    }
}

bool button_task_is_pressed(platform_button_t id)
{
    return buttons[id].state == BUTTON_PRESSED || buttons[id].state == BUTTON_RELEASE_FILTER;
}

uint32_t button_task_get_press_count(platform_button_t id)
{
    return buttons[id].press_count;
}
