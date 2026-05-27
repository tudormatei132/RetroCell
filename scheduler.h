#pragma once
#include <stdint.h>

#define SCHEDULER_MAX_TASKS 8

typedef enum {
    TASK_READY,
    TASK_SUSPENDED,
} task_state_t;

typedef struct {
    void        (*run)(void);
    uint32_t    period;     // interval intre executii, in tick-uri (ms)
    uint32_t    last_run;   // tick-ul la care a rulat ultima oara
    task_state_t state;
} task_t;

typedef struct {
    task_t  tasks[SCHEDULER_MAX_TASKS];
    uint8_t count;
} scheduler_t;

void    scheduler_init(scheduler_t *s);
int8_t  scheduler_add_task(scheduler_t *s, void (*run)(void), uint32_t period);
void    scheduler_suspend(scheduler_t *s, void (*run)(void));
void    scheduler_resume(scheduler_t *s, void (*run)(void));
void    scheduler_run(scheduler_t *s, uint32_t tick);
