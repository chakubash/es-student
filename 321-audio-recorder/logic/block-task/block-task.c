#include "block-task/block-task.h"
#include "platform/platform.h"
#include <stddef.h>

static block_task_callback_t report;
static uint32_t sample_count;

bool block_task_start(uint32_t count, block_task_callback_t on_block)
{
    if (report != NULL || !platform_block_start(count))
    {
        return false;
    }
    report = on_block;
    sample_count = count;
    return true;
}

void block_task_handle(void)
{
    if (report != NULL && platform_block_done())
    {
        block_task_callback_t callback = report;
        report = NULL;
        callback(platform_block_samples(), sample_count, platform_block_time_us());
    }
}
