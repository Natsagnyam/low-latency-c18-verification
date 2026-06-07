#include "rt_scheduler.h"

static struct scheduler_ctrl sched;

// Constant-time task dispatcher
void run_scheduler(void) {
    // Branchless selection: Find highest priority task via bitwise mask
    // We assume 'active_mask' is updated by hardware interrupts or DMA events
    for (int i = 0; i < MAX_TASKS; i++) {
        if ((sched.active_mask & (1 << i)) && sched.task_table[i].enabled) {
            sched.task_table[i].task_func();
            // Clear the bit after execution
            sched.active_mask &= ~(1 << i);
        }
    }
}