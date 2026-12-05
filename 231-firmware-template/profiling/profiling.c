#include "profiling/profiling.h"

#if PROFILING_ENABLED
#include "pico/time.h"
#include <stddef.h>

typedef struct
{
    const char *name;
    uint32_t start_us;
    uint32_t count;
    uint64_t total_us;
    uint32_t max_us;
    bool started;
} stopwatch_t;

static stopwatch_t watches[PROFILING_STOPWATCH_COUNT];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id < PROFILING_STOPWATCH_COUNT)
    {
        watches[id] = (stopwatch_t){.name = name};
    }
}

void profiling_start(uint32_t id)
{
    stopwatch_t *watch = &watches[id];
    watch->start_us = time_us_32();
    watch->started = true;
}

void profiling_stop(uint32_t id)
{
    stopwatch_t *watch = &watches[id];
    if (!watch->started)
    {
        return;
    }
    const uint32_t elapsed_us = time_us_32() - watch->start_us;
    watch->started = false;
    watch->count++;
    watch->total_us += elapsed_us;
    if (elapsed_us > watch->max_us)
    {
        watch->max_us = elapsed_us;
    }
}

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id >= PROFILING_STOPWATCH_COUNT || watches[id].name == NULL)
    {
        return false;
    }
    const stopwatch_t *watch = &watches[id];
    result->name = watch->name;
    result->count = watch->count;
    result->mean_us = watch->count ? (double)watch->total_us / watch->count : 0.0;
    result->max_us = watch->max_us;
    return true;
}

void profiling_reset(void)
{
    for (uint32_t i = 0; i < PROFILING_STOPWATCH_COUNT; i++)
    {
        const char *name = watches[i].name;
        watches[i] = (stopwatch_t){.name = name};
    }
}
#else
void profiling_stopwatch_init(uint32_t id, const char *name)
{
    (void)id;
    (void)name;
}

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    (void)id;
    (void)result;
    return false;
}

void profiling_reset(void)
{
}
#endif
