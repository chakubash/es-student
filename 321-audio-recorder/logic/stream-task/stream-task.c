#include "stream-task/stream-task.h"
#include "platform/platform.h"
#include <stddef.h>

_Static_assert(sizeof(stream_header_t) == 6, "Unexpected stream header layout");
static stream_task_callback_t send_frame;
static stream_state_t state;
static uint8_t bits;
static uint32_t frame_count;
static uint32_t sample_count;

void stream_task_init(stream_task_callback_t on_frame)
{
    send_frame = on_frame;
}

void stream_task_handle(void)
{
    if (state != STREAM_STATE_RUN)
    {
        return;
    }
    uint32_t count;
    const uint8_t *data = platform_stream_next(&count);
    if (data == NULL)
    {
        return;
    }
    stream_header_t header = { STREAM_SYNC_WORD, (uint16_t)frame_count, (uint16_t)count };
    send_frame(&header, data, count * (bits / 8u));
    platform_stream_release();
    frame_count++;
    sample_count += count;
}

bool stream_task_start(uint8_t new_bits)
{
    if (state == STREAM_STATE_RUN || !platform_stream_start(new_bits))
    {
        return false;
    }
    bits = new_bits;
    frame_count = 0;
    sample_count = 0;
    state = STREAM_STATE_RUN;
    return true;
}

void stream_task_stop(void)
{
    platform_stream_stop();
    state = STREAM_STATE_IDLE;
}

stream_state_t stream_task_get_state(void)
{
    return state;
}

uint8_t stream_task_get_bits(void)
{
    return bits;
}

uint32_t stream_task_get_frames(void)
{
    return frame_count;
}

uint32_t stream_task_get_samples(void)
{
    return sample_count;
}

uint32_t stream_task_get_overruns(void)
{
    return platform_stream_overruns();
}
