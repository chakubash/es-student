#include "api/api-commands.h"
#include "device/device.h"
#include "firmware.h"
#include "profiling/profiling.h"
#include "systime/systime.h"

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
    printf("name: %s\n", DEVICE_NAME);
    printf("version: %s\n", FIRMWARE_VERSION);
    printf("project: %s\n", DEVICE_PROJECT);
    printf("repo: %s\n", DEVICE_REPO);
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

static void cmd_calc_pi(const command_t *command)
{
    uint32_t terms = 1000000;
    if (command->argc > 1 || (command->argc == 1 && !parse_u32(command->argv[0], &terms)))
    {
        puts("error: usage calc_pi [terms]");
        return;
    }
    if (terms == 0)
    {
        puts("error: terms must be greater than 0");
        return;
    }
    uint64_t start = systime_us();
    double sum = 0.0;
    for (uint32_t i = 0; i < terms; i++)
    {
        double term = 1.0 / (2.0 * i + 1.0);
        sum += (i & 1u) ? -term : term;
    }
    volatile double pi = 4.0 * sum;
    uint64_t elapsed = systime_us() - start;
    printf("pi: %.9f\n", pi);
    printf("time: %llu ms\n", (unsigned long long)(elapsed / 1000));
}

static void cmd_main_time_exec(const command_t *command)
{
    (void)command;
    printf("iteration avg %.2f us, max %u us\n", profiling_avg_us(), (unsigned)profiling_max_us());
}

static void cmd_main_time_reset(const command_t *command)
{
    (void)command;
    profiling_reset_max();
    puts("max reset");
}

const api_command_t api_commands[] = {
    {"info", "device passport", cmd_info},
    {"uptime", "time since reset", cmd_uptime},
    {"calc_pi", "calculate pi: calc_pi [terms]", cmd_calc_pi},
    {"main_time_exec", "superloop iteration: average and maximum", cmd_main_time_exec},
    {"main_time_reset", "reset maximum iteration", cmd_main_time_reset},
};

const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);
