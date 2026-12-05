#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef enum { PI_IDLE, PI_RUNNING, PI_DONE } pi_state_t;

bool pi_task_start(uint32_t terms);
void pi_task_handle(void);
pi_state_t pi_task_state(void);
bool pi_task_get_result(double *value, uint64_t *elapsed_ms);
