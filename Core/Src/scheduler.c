#include "scheduler.h"

#include "main.h"
static inline uint32_t sch_irq_save(void) { uint32_t p = __get_PRIMASK(); __disable_irq(); return p; }
#define SCH_ENTER()   sch_irq_save()
#define SCH_EXIT(p)   do { if (!(p)) __enable_irq(); } while (0)


static sTask    SCH_tasks_G[SCH_MAX_TASKS];
static uint8_t  SCH_count    = 0;
static uint32_t SCH_next_id  = 1;
static uint32_t SCH_lag      = 0;   // số tick đã trôi khi task đầu đã sẵn sàng nhưng chưa được chạy 
static uint32_t SCH_ticks    = 0;   // bộ đếm tick tự do, dùng để bù thời gian chạy của task chu kỳ 
static uint32_t SCH_running_id      = SCH_NO_TASK_ID;
static uint8_t  SCH_running_deleted = 0;

// Chèn task vào đúng vị trí. Gọi khi đã tắt ngắt.
static uint8_t sch_insert(void (*fn)(void), uint32_t delay, uint32_t period, uint32_t id)
{
    uint8_t pos = 0;
    uint32_t rem = delay;
    if (SCH_count >= SCH_MAX_TASKS) return 0;

    while (pos < SCH_count && rem >= SCH_tasks_G[pos].Delay) {  // bằng nhau -> chèn sau 
        rem -= SCH_tasks_G[pos].Delay;
        pos++;
    }
    for (uint8_t i = SCH_count; i > pos; i--) SCH_tasks_G[i] = SCH_tasks_G[i - 1];

    SCH_tasks_G[pos].pTask  = fn;
    SCH_tasks_G[pos].Delay  = rem;
    SCH_tasks_G[pos].Period = period;
    SCH_tasks_G[pos].RunMe  = (pos == 0 && rem == 0) ? 1 : 0;
    SCH_tasks_G[pos].TaskID = id;
    SCH_count++;

    if (pos + 1 < SCH_count) SCH_tasks_G[pos + 1].Delay -= rem;  // task phía sau -> giữ nguyên thời điểm tuyệt đối
    return 1;  // Trả 1 nếu thành công
}

// Xóa phần tử ở chỉ số idx, cộng dồn Delay cho task kế tiếp. Gọi khi đã tắt ngắt. 
static void sch_remove_at(uint8_t idx)
{
    if (idx + 1 < SCH_count) SCH_tasks_G[idx + 1].Delay += SCH_tasks_G[idx].Delay;
    for (uint8_t i = idx; i + 1 < SCH_count; i++) SCH_tasks_G[i] = SCH_tasks_G[i + 1];
    SCH_count--;
}

void SCH_Init(void)
{
    uint32_t pm = SCH_ENTER();
    SCH_count = 0; SCH_lag = 0; SCH_ticks = 0; SCH_next_id = 1;
    SCH_running_id = SCH_NO_TASK_ID; SCH_running_deleted = 0;
    SCH_EXIT(pm);
}

uint32_t SCH_Add_Task(void (*pFunc)(void), uint32_t DELAY, uint32_t PERIOD)
{
    uint32_t id, pm;
    if (pFunc == 0) return SCH_NO_TASK_ID;
    pm = SCH_ENTER();
    id = SCH_next_id;
    if (!sch_insert(pFunc, DELAY, PERIOD, id)) { SCH_EXIT(pm); return SCH_NO_TASK_ID; }
    SCH_next_id++;
    if (SCH_next_id == SCH_NO_TASK_ID || SCH_next_id == 0) SCH_next_id = 1;
    SCH_EXIT(pm);
    return id;
}

uint8_t SCH_Delete_Task(uint32_t taskID)
{
    uint32_t pm = SCH_ENTER();
    for (uint8_t i = 0; i < SCH_count; i++) {
        if (SCH_tasks_G[i].TaskID == taskID) {
            sch_remove_at(i);
            if (i == 0 && SCH_count > 0 && SCH_tasks_G[0].Delay == 0) SCH_tasks_G[0].RunMe = 1;
            if (SCH_count == 0) SCH_lag = 0;
            SCH_EXIT(pm);
            return 1;
        }
    }
    if (taskID == SCH_running_id) {          // task chu kỳ tự xóa chính nó khi đang chạy 
        SCH_running_deleted = 1;
        SCH_EXIT(pm);
        return 1;
    }
    SCH_EXIT(pm);
    return 0;
}

// Gọi trong ngắt timer mỗi tick 
void SCH_Update(void)
{
    SCH_ticks++;
    if (SCH_count == 0) return;
    if (SCH_tasks_G[0].Delay > 0) SCH_tasks_G[0].Delay--;
    else if (SCH_lag < 0xFFFF) SCH_lag++;                // task đầu đã chín mà chưa kịp chạy 
    if (SCH_tasks_G[0].Delay == 0) SCH_tasks_G[0].RunMe = 1;
}



void SCH_Dispatch_Tasks(void)
{
    for (;;) {
        sTask t; uint32_t late, t_start, used, next_delay;
        uint32_t pm = SCH_ENTER();
        if (SCH_count == 0 || SCH_tasks_G[0].RunMe == 0) { SCH_EXIT(pm); return; }

        t = SCH_tasks_G[0];
        late = SCH_lag;                                  // task này đã bị trễ bao nhiêu tick
        sch_remove_at(0);

        // bù các tick bị trễ cho task kế tiếp để không bị trôi thời gian
        while (SCH_lag > 0 && SCH_count > 0 && SCH_tasks_G[0].Delay > 0) { SCH_tasks_G[0].Delay--; SCH_lag--; }
        if (SCH_count == 0) SCH_lag = 0;
        if (SCH_count > 0 && SCH_tasks_G[0].Delay == 0) SCH_tasks_G[0].RunMe = 1;

        SCH_running_id = t.TaskID; SCH_running_deleted = 0;
        t_start = SCH_ticks;
        SCH_EXIT(pm);

        t.pTask();                                 

        pm = SCH_ENTER();
        if (t.Period > 0 && !SCH_running_deleted) {
            // đặt lại theo thời điểm chính xác -> không trôi chu kỳ
            used = late + (SCH_ticks - t_start);
            next_delay = t.Period - (used % t.Period);
            if (next_delay == 0U) next_delay = t.Period;
            sch_insert(t.pTask, next_delay, t.Period, t.TaskID);
        }
        SCH_running_id = SCH_NO_TASK_ID;
        SCH_EXIT(pm);
    }
}
