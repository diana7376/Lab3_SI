#ifndef OS_SEQ_SCHEDULER_H
#define OS_SEQ_SCHEDULER_H

#include <Arduino.h>

typedef void (*TaskFunc)(void);

typedef struct
{
    TaskFunc taskFunc;  // pointer la funcția task-ului
    int      rec;       // recurența în ms
    int      offset;    // offset în ms
    int      recCnt;    // contor recurență
} Task_t;

enum
{
    TASK_LED_BLINK_ID = 0,
    TASK_BUTTON_READ_ID,
    TASK_CONSUMER_ID,
    MAX_OF_TASKS
};

extern Task_t g_tasks[MAX_OF_TASKS];

void osSeqSchedulerTaskInit(Task_t *task, TaskFunc func, int rec, int offset);
void osSeqSchedulerSetup(void);
void osSeqSchedulerLoop(void);
void osSeqSchedulerOnTick(void);   // apelat la fiecare tick de 1 ms

#endif
