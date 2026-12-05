#ifndef PROFILING_H
#define PROFILING_H

#include <stdint.h>

void profiling_init(void);
void profiling_iteration(void);
float profiling_avg_us(void);
uint32_t profiling_max_us(void);
void profiling_reset_max(void);

#endif
