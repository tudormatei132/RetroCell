#include "scheduler.h"
#include <stddef.h>

void scheduler_init(scheduler_t *s)
{
    s->count = 0;
}

int8_t scheduler_add_task(scheduler_t *s, void (*run)(void), uint32_t period)
{
    if (s->count >= SCHEDULER_MAX_TASKS)
        return -1;

    task_t *t  = &s->tasks[s->count++];
    t->run      = run;
    t->period   = period;
    t->last_run = 0;
    t->state    = TASK_READY;
    return 0;
}

void scheduler_suspend(scheduler_t *s, void (*run)(void))
{
    for (uint8_t i = 0; i < s->count; i++)
        if (s->tasks[i].run == run)
            s->tasks[i].state = TASK_SUSPENDED;
}

void scheduler_resume(scheduler_t *s, void (*run)(void))
{
    for (uint8_t i = 0; i < s->count; i++)
        if (s->tasks[i].run == run)
            s->tasks[i].state = TASK_READY;
}

void scheduler_run(scheduler_t *s, uint32_t tick)
{
    for (uint8_t i = 0; i < s->count; i++) {
        task_t *t = &s->tasks[i];
        if (t->state == TASK_SUSPENDED)
            continue;
        if (tick - t->last_run >= t->period) {
            t->last_run = tick;
            t->run();
        }
    }
}
