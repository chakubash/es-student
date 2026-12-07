#include "pi-task/pi-task.h"
#include "systime/systime.h"

// При 125 МГц около 5 мкс на член. Порция из 80 укладывается в 0,5 мс.
enum { PI_TERMS_PER_CALL = 80 };

static pi_state_t state;
static uint32_t terms;
static uint32_t pi_k;
static uint64_t started_ms;
static uint64_t elapsed_ms;
static double sum;

bool pi_task_start(uint32_t new_terms)
{
    if (state == PI_RUNNING || new_terms == 0)
    {
        return false;
    }
    terms = new_terms;
    pi_k = 0;
    sum = 0;
    started_ms = systime_ms();
    state = PI_RUNNING;
    return true;
}

void pi_task_handle(void)
{
    if (state != PI_RUNNING)
    {
        return;
    }
    const uint32_t remaining = terms - pi_k;
    const uint32_t end = pi_k + (remaining < PI_TERMS_PER_CALL ? remaining : PI_TERMS_PER_CALL);
    while (pi_k < end)
    {
        double term = 1.0 / (2.0 * pi_k + 1.0);
        sum += (pi_k & 1u) ? -term : term;
        pi_k++;
    }
    if (pi_k == terms)
    {
        elapsed_ms = systime_ms() - started_ms;
        state = PI_DONE;
    }
}

pi_state_t pi_task_state(void)
{
    return state;
}

bool pi_task_get_result(double *value, uint64_t *time_ms)
{
    if (state != PI_DONE)
    {
        return false;
    }
    *value = 4.0 * sum;
    *time_ms = elapsed_ms;
    return true;
}
