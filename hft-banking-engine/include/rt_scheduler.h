#ifndef RT_SCHEDULER_H
#define RT_SCHEDULER_H

#include <stdint.h>

#define MAX_TASKS 8

typedef struct {
    void (*task_func)(void);
    uint32_t priority;
    uint8_t enabled;
} task_t;

// The Scheduler Control Plane: Padded to prevent cache-line contention
struct scheduler_ctrl {
    uint8_t pad1[124];
    task_t task_table[MAX_TASKS];
    uint32_t active_mask; // Bitmask of tasks ready to execute
    uint8_t pad2[124];
} __attribute__((aligned(64)));

#endif