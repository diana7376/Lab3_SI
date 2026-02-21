#include "os_seq_scheduler.h"

Task_t g_tasks[MAX_OF_TASKS];

void osSeqSchedulerTaskInit(Task_t *task, TaskFunc func, int rec, int offset)
{
    task->taskFunc = func;
    task->rec      = rec;
    task->offset   = offset;
    task->recCnt   = offset;   // inițial contorul pornește din offset
}

void osSeqSchedulerSetup(void)
{
    extern void TaskLedBlink(void);
    extern void TaskButtonRead(void);
    extern void TaskConsumer(void);

    osSeqSchedulerTaskInit(&g_tasks[TASK_LED_BLINK_ID],   TaskLedBlink,   500, 0);
    osSeqSchedulerTaskInit(&g_tasks[TASK_BUTTON_READ_ID], TaskButtonRead, 20,  1);
    osSeqSchedulerTaskInit(&g_tasks[TASK_CONSUMER_ID],    TaskConsumer,   100, 2);
}

void osSeqSchedulerOnTick(void)
{
    for (int i = 0; i < MAX_OF_TASKS; ++i)
    {
        if (g_tasks[i].recCnt > 0)
            g_tasks[i].recCnt--;
    }
}

void osSeqSchedulerLoop(void)
{
    for (int i = 0; i < MAX_OF_TASKS; ++i)
    {
        if (g_tasks[i].recCnt <= 0)
        {
            g_tasks[i].recCnt = g_tasks[i].rec;
            if (g_tasks[i].taskFunc != nullptr)
                g_tasks[i].taskFunc();
        }
    }
}
