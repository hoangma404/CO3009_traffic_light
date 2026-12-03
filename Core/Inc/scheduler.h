#ifndef SCHEDULER_H
#define SCHEDULER_H
#include <stdint.h>
#define SCH_MAX_TASKS 20
#define SCH_NO_TASK_ID 0xFFFFFFFF

typedef struct {
    void   (*pTask)(void);
    uint32_t Delay;     // tick còn lại (tương đối so với task trước)
    uint32_t Period;    // 0 = one shot
    uint8_t  RunMe;
    uint32_t TaskID;
} sTask;

void     SCH_Init(void);
uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD);
uint8_t  SCH_Delete_Task(uint32_t taskID);  
void     SCH_Update(void);                  
void     SCH_Dispatch_Tasks(void);          
#endif
