#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stdio.h>
#include "pico/stdio.h"
#include "pico/error.h"

static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint32_t length;
static bool overflow;
static command_t command;

void stdio_text_protocol_init(void)
{
    length = 0;
    overflow = false;
}

static const command_t *parse_line(void)
{
    command = (command_t){.truncated = overflow};
    char *word = line;
    while (*word != '\0')
    {
        if (*word == ' ')
        {
            word++;
            continue;
        }

        if (command.name == NULL)
        {
            command.name = word;
        }
        else if (command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS)
        {
            command.argv[command.argc++] = word;
        }
        else
        {
            command.truncated = true;
            break;
        }

        while (*word != '\0' && *word != ' ')
        {
            word++;
        }
        if (*word == ' ')
        {
            *word++ = '\0';
        }
    }
    return (command.name != NULL || command.truncated) ? &command : NULL;
}

const command_t *stdio_text_protocol_handle(void)
{
    int symbol = getchar_timeout_us(0);
    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }
    if (symbol == '\r' || symbol == '\n')
    {
        if (length == 0)
        {
            return NULL;
        }
        putchar('\n');
        line[length] = '\0';
        const command_t *result = parse_line();
        length = 0;
        overflow = false;
        return result;
    }
    if ((symbol == '\b' || symbol == 0x7f) && length != 0)
    {
        length--;
        overflow = false;
        printf("\b \b");
    }
    if (symbol >= 0x20 && symbol <= 0x7e)
    {
        if (length + 1 < sizeof(line))
        {
            line[length++] = (char)symbol;
            putchar(symbol);
        }
        else
        {
            overflow = true;
        }
    }
    return NULL;
}
