#include "task.h"
#include "heap.h"
#include "console.h"
#include "paging.h"
#include "gdt.h"

/*
 * Task/Process management
 */

static Task task_array[MAX_TASKS];
static u32 task_count = 0;
u32 current_task_index = 0;

void task_init(void)
{
    // Clear task array
    for (u32 i = 0; i < MAX_TASKS; i++)
    {
        task_array[i].pid = 0;
        task_array[i].state = TASK_STATE_CREATED;
        task_array[i].kernel_stack = 0;
        task_array[i].user_stack = 0;
        task_array[i].entry_point = 0;
        task_array[i].exit_code = 0;
    }

    // Create the current kernel execution context as task 0
    task_array[0].pid = 1;
    task_array[0].priority = 31;
    task_array[0].state = TASK_STATE_RUNNING;
    task_array[0].kernel_stack = 0;
    task_array[0].user_stack = 0;
    task_array[0].entry_point = 0;
    task_array[0].exit_code = 0;

    u64 current_rsp = 0;
    u64 current_rbp = 0;
    asm volatile("mov %%rsp, %0" : "=r"(current_rsp));
    asm volatile("mov %%rbp, %0" : "=r"(current_rbp));
    task_array[0].regs.rsp = current_rsp;
    task_array[0].regs.rbp = current_rbp;
    task_array[0].regs.rip = 0;
    task_array[0].regs.rflags = 0;
    asm volatile("mov %%cr3, %0" : "=r"(task_array[0].regs.cr3));

    task_count = 1;
    current_task_index = 0;

    console_println("[OK] Task management initialized");
}

// Extended debug: dump GDTR/IDTR and decode descriptors for selectors + IDT entry
static void dump_gdtr_idt_debug(u16 user_cs, u16 user_ss, u8 vec)
{
    struct
    {
        u16 size;
        u64 base;
    } __attribute__((packed)) gdtr, idtr;

    asm volatile("sgdt %0" : "=m"(gdtr));
    asm volatile("sidt %0" : "=m"(idtr));

    console_println("[DBG GDT/IDT] GDTR:");
    console_print(" base=");
    serial_write_hex_raw(gdtr.base);
    serial_write_string_raw("\n");
    console_print(" limit=");
    serial_write_hex_raw(gdtr.size);
    serial_write_string_raw("\n");

    console_println("[DBG GDT/IDT] IDTR:");
    console_print(" base=");
    serial_write_hex_raw(idtr.base);
    serial_write_string_raw("\n");
    console_print(" limit=");
    serial_write_hex_raw(idtr.size);
    serial_write_string_raw("\n");

    u64 *gdt_ptr = (u64 *)gdtr.base;
    u16 sels[2] = {user_ss, user_cs};
    const char *names[2] = {"user_ss", "user_cs"};
    for (int i = 0; i < 2; ++i)
    {
        u16 sel = sels[i];
        u64 desc_low = 0, desc_high = 0;
        if (sel == 0)
        {
            console_print("[DBG GDT] ");
            console_print(names[i]);
            console_println(" = NULL selector");
            continue;
        }
        u16 index = sel >> 3;
        u64 *entry = (u64 *)((u8 *)gdtr.base + (index * 8));
        desc_low = entry[0];
        desc_high = entry[1];
        console_print("[DBG GDT] ");
        console_print(names[i]);
        console_print(" idx=");
        console_print_hex(index);
        serial_write_string_raw(" desc_low=");
        serial_write_hex_raw(desc_low);
        serial_write_string_raw(" desc_high=");
        serial_write_hex_raw(desc_high);
        serial_write_string_raw("\n");
    }

    u8 v = vec;
    u8 *idt_base = (u8 *)idtr.base;
    u64 idt_low = 0, idt_high = 0;
    u64 *idt_entry = (u64 *)(idt_base + (v * 16));
    idt_low = idt_entry[0];
    idt_high = idt_entry[1];
    console_print("[DBG IDT] vec=");
    console_print_hex(v);
    serial_write_string_raw(" entry_low=");
    serial_write_hex_raw(idt_low);
    serial_write_string_raw(" entry_high=");
    serial_write_hex_raw(idt_high);
    serial_write_string_raw("\n");
}

u32 task_create_user(u64 entry_point, u32 priority)
{
    if (task_count >= MAX_TASKS)
    {
        console_println("ERROR: Max tasks reached");
        return 0xFFFFFFFF;
    }

    u32 pid = task_count + 1;
    Task *task = &task_array[task_count];

    task->pid = pid;
    task->priority = priority & 0x1F;
    task->state = TASK_STATE_READY;
    task->entry_point = entry_point;
    task->exit_code = 0;

    task->kernel_stack = (u64)kmalloc(16 * 1024);
    if (!task->kernel_stack)
    {
        console_println("ERROR: Failed to allocate kernel stack");
        return 0xFFFFFFFF;
    }

    task->user_stack = (u64)kmalloc(64 * 1024);
    if (!task->user_stack)
    {
        console_println("ERROR: Failed to allocate user stack");
        kfree((void *)task->kernel_stack);
        return 0xFFFFFFFF;
    }

    RegisterContext *ctx = &task->regs;

    ctx->rax = 0;
    ctx->rbx = 0;
    ctx->rcx = 0;
    ctx->rdx = 0;
    ctx->rsi = 0;
    ctx->rdi = 0;
    ctx->rbp = 0;
    ctx->rsp = 0;
    ctx->r8 = 0;
    ctx->r9 = 0;
    ctx->r10 = 0;
    ctx->r11 = 0;
    ctx->r12 = 0;
    ctx->r13 = 0;
    ctx->r14 = 0;
    ctx->r15 = 0;

    ctx->rsp = task->user_stack + (64 * 1024);
    ctx->rbp = ctx->rsp;
    ctx->rip = entry_point;
    ctx->rflags = 0x202;
    asm volatile("mov %%cr3, %0" : "=r"(ctx->cr3));

    task_count++;
    return pid;
}

u32 task_create_kernel(u64 entry_point)
{
    if (task_count >= MAX_TASKS)
    {
        console_println("ERROR: Max tasks reached");
        return 0xFFFFFFFF;
    }

    u32 pid = task_count + 1;
    Task *task = &task_array[task_count];

    task->pid = pid;
    task->priority = 31;
    task->state = TASK_STATE_READY;
    task->entry_point = entry_point;
    task->exit_code = 0;

    task->kernel_stack = (u64)kmalloc(16 * 1024);
    if (!task->kernel_stack)
    {
        console_println("ERROR: Failed to allocate kernel stack");
        return 0xFFFFFFFF;
    }

    task->user_stack = 0;
    task->regs.rax = 0;
    task->regs.rbx = 0;
    task->regs.rcx = 0;
    task->regs.rdx = 0;
    task->regs.rsi = 0;
    task->regs.rdi = 0;
    task->regs.rbp = 0;
    task->regs.rsp = task->kernel_stack + (16 * 1024);
    task->regs.r8 = 0;
    task->regs.r9 = 0;
    task->regs.r10 = 0;
    task->regs.r11 = 0;
    task->regs.r12 = 0;
    task->regs.r13 = 0;
    task->regs.r14 = 0;
    task->regs.r15 = 0;
    task->regs.rip = entry_point;
    task->regs.rflags = 0x202;
    asm volatile("mov %%cr3, %0" : "=r"(task->regs.cr3));

    task_count++;
    return pid;
}

Task *task_get_current(void)
{
    if (current_task_index < task_count)
    {
        return &task_array[current_task_index];
    }
    return (Task *)0;
}

Task *task_get_by_pid(u32 pid)
{
    for (u32 i = 0; i < task_count; i++)
    {
        if (task_array[i].pid == pid)
        {
            return &task_array[i];
        }
    }
    return (Task *)0;
}

u32 task_schedule(void)
{
    if (task_count == 0)
    {
        return current_task_index;
    }

    u32 start = (current_task_index + 1) % task_count;
    u32 next = start;

    while (1)
    {
        if (task_array[next].state == TASK_STATE_READY ||
            task_array[next].state == TASK_STATE_RUNNING)
        {
            return next;
        }

        next = (next + 1) % task_count;
        if (next == start)
        {
            return current_task_index;
        }
    }
}

static void task_switch_internal(Task *current_task __attribute__((unused)), Task *next_task __attribute__((unused))) __attribute__((naked));
static void task_switch_internal(Task *current_task __attribute__((unused)), Task *next_task __attribute__((unused)))
{
    asm volatile(
        "movq %rax, 0(%rdi)\n"
        "movq %rbx, 8(%rdi)\n"
        "movq %rcx, 16(%rdi)\n"
        "movq %rdx, 24(%rdi)\n"
        "movq %rsi, 32(%rdi)\n"
        "movq %rdi, 40(%rdi)\n"
        "movq %rbp, 48(%rdi)\n"
        "movq %rsp, 56(%rdi)\n"
        "movq %r8, 64(%rdi)\n"
        "movq %r9, 72(%rdi)\n"
        "movq %r10, 80(%rdi)\n"
        "movq %r11, 88(%rdi)\n"
        "movq %r12, 96(%rdi)\n"
        "movq %r13, 104(%rdi)\n"
        "movq %r14, 112(%rdi)\n"
        "movq %r15, 120(%rdi)\n"
        "movq (%rsp), %rax\n"
        "movq %rax, 128(%rdi)\n"
        "pushfq\n"
        "popq %rax\n"
        "movq %rax, 136(%rdi)\n"
        "movq %cr3, %rax\n"
        "movq %rax, 144(%rdi)\n"

        "movq 144(%rsi), %rax\n"
        "movq %rax, %cr3\n"
        "movq 56(%rsi), %rsp\n"
        "movq 0(%rsi), %rax\n"
        "movq 8(%rsi), %rbx\n"
        "movq 16(%rsi), %rcx\n"
        "movq 24(%rsi), %rdx\n"
        "movq 32(%rsi), %rsi\n"
        "movq 40(%rsi), %rdi\n"
        "movq 48(%rsi), %rbp\n"
        "movq 64(%rsi), %r8\n"
        "movq 72(%rsi), %r9\n"
        "movq 80(%rsi), %r10\n"
        "movq 88(%rsi), %r11\n"
        "movq 96(%rsi), %r12\n"
        "movq 104(%rsi), %r13\n"
        "movq 112(%rsi), %r14\n"
        "movq 120(%rsi), %r15\n"
        "movq 136(%rsi), %rcx\n"
        "pushq %rcx\n"
        "popfq\n"
        "movq 128(%rsi), %rdx\n"
        "jmp *%rdx\n");
}

void task_switch(Task *current_task, Task *next_task)
{
    if (!current_task || !next_task || current_task == next_task)
    {
        return;
    }

    task_switch_internal(current_task, next_task);
}

void task_start_user(u32 pid)
{
    Task *task = task_get_by_pid(pid);
    if (!task)
    {
        console_println("ERROR: task_start_user invalid pid");
        return;
    }

    Task *current = task_get_current();
    if (!current)
    {
        console_println("ERROR: no current task");
        return;
    }

    u64 current_rsp = 0;
    u64 current_rbp = 0;
    asm volatile("mov %%rsp, %0" : "=r"(current_rsp));
    asm volatile("mov %%rbp, %0" : "=r"(current_rbp));

    current->regs.rsp = current_rsp;
    current->regs.rbp = current_rbp;
    current->regs.rip = (u64) && kernel_resume;
    current->regs.rflags = 0x202;

    current->state = TASK_STATE_READY;
    task->state = TASK_STATE_RUNNING;
    current_task_index = task->pid - 1;

    u64 user_rsp = task->regs.rsp;
    u64 user_rip = task->regs.rip;
    u64 rflags = task->regs.rflags;
    u64 cs = USER_CODE_SELECTOR;
    u64 ss = USER_DATA_SELECTOR;

    serial_write_string_raw("[TASK_DBG] about to iretq with:\n");
    serial_write_string_raw("user_rsp=");
    serial_write_hex_raw(user_rsp);
    serial_write_string_raw("\nuser_rip=");
    serial_write_hex_raw(user_rip);
    serial_write_string_raw("\ncs=");
    serial_write_hex_raw(cs);
    serial_write_string_raw("\nss=");
    serial_write_hex_raw(ss);
    serial_write_string_raw("\n");

    dump_gdtr_idt_debug((u16)cs, (u16)ss, 0x80);

    serial_write_string_raw("[TASK_DBG] about to switch DS/ES and iretq\n");
    asm volatile(
        "xorq %%rax, %%rax\n"
        "movq %4, %%rax\n"
        "movw %%ax, %%ds\n"
        "movw %%ax, %%es\n"
        "pushq %4\n"
        "pushq %0\n"
        "pushq %1\n"
        "pushq %2\n"
        "pushq %3\n"
        "iretq\n"
        :
        : "r"(user_rsp), "r"(rflags), "r"(cs), "r"(user_rip), "r"(ss)
        : "memory", "rax");

kernel_resume:
    return;
}

void task_yield(void)
{
    if (task_count == 0)
        return;

    u32 current_index = current_task_index;
    u32 next_index = task_schedule();
    if (next_index == current_index)
        return;

    Task *current = &task_array[current_index];
    Task *next = &task_array[next_index];

    current->state = TASK_STATE_READY;
    current_task_index = next_index;

    task_switch(current, next);
}

void task_exit(u32 exit_code)
{
    if (task_count == 0)
        return;

    u32 current_index = current_task_index;
    Task *current = &task_array[current_index];
    current->exit_code = exit_code;
    current->state = TASK_STATE_EXITED;

    u32 next_index = task_schedule();
    if (next_index == current_index)
    {
        while (1)
        {
            __asm__ volatile("hlt");
        }
    }

    Task *next = &task_array[next_index];
    next->state = TASK_STATE_RUNNING;
    current_task_index = next_index;
    task_switch(current, next);
}
