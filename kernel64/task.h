#ifndef NUSANTARA64_TASK_H
#define NUSANTARA64_TASK_H

#include "types.h"

/*
 * Task/Process management for userspace
 * Implements task switching and process isolation
 */

// Task state
typedef enum
{
    TASK_STATE_CREATED = 0,
    TASK_STATE_READY = 1,
    TASK_STATE_RUNNING = 2,
    TASK_STATE_BLOCKED = 3,
    TASK_STATE_EXITED = 4,
} TaskState;

// CPU registers saved on task switch (x86-64)
typedef struct
{
    u64 rax, rbx, rcx, rdx;
    u64 rsi, rdi, rbp, rsp;
    u64 r8, r9, r10, r11;
    u64 r12, r13, r14, r15;
    u64 rip;
    u64 rflags;
    u64 cr3; // Page table base (for process isolation)
} __attribute__((packed)) RegisterContext;

// Task Control Block (TCB)
typedef struct
{
    u32 pid;              // Process ID
    u32 priority;         // Priority (higher = more important, 0-31)
    TaskState state;      // Current task state
    RegisterContext regs; // Saved CPU context
    u64 kernel_stack;     // Kernel stack for this task
    u64 user_stack;       // User stack (in user space)
    u64 entry_point;      // Entry address for execution
    u32 exit_code;        // Exit code when task finishes
} Task;

// Maximum tasks in system
#define MAX_TASKS 32

// Kernel task (always at index 0, privileged, no user mode)
#define KERNEL_TASK_PID 0

// Current running task index
extern u32 current_task_index;

/*
 * Functions
 */

// Initialize task management
void task_init(void);

// Create new task
u32 task_create_user(u64 entry_point, u32 priority);

// Create kernel task (for internal use)
u32 task_create_kernel(u64 entry_point);

// Get current task
Task *task_get_current(void);

// Get task by ID
Task *task_get_by_pid(u32 pid);

// Switch to next ready task (scheduler)
u32 task_schedule(void);

// Switch context and load registers
void task_switch(Task *current_task, Task *next_task);

// Start execution of a user task in ring 3
void task_start_user(u32 pid);

// Current task yields control
void task_yield(void);

// Exit current task
void task_exit(u32 exit_code);

#endif
