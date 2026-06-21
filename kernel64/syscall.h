#ifndef NUSANTARA64_SYSCALL_H
#define NUSANTARA64_SYSCALL_H

#include "types.h"

/*
 * Syscall interface for userspace
 * User programs call via int 0x80
 */

// Syscall numbers
#define SYS_WRITE 1   // Write to console
#define SYS_EXIT 60   // Exit process
#define SYS_YIELD 250 // Yield CPU
#define SYS_GETPID 39 // Get process ID
#define SYS_SLEEP 35  // Sleep N milliseconds

// Syscall return codes
#define SYSCALL_OK 0
#define SYSCALL_ERR -1

/*
 * Syscall dispatcher
 * Called from int 0x80 handler
 *
 * Arguments passed via registers:
 *   RAX: syscall number
 *   RDI: arg1
 *   RSI: arg2
 *   RDX: arg3
 *   R10: arg4
 *   R8:  arg5
 *
 * Return:
 *   RAX: return value
 */
u64 syscall_dispatch(u64 syscall_num, u64 arg1, u64 arg2, u64 arg3);

// Individual syscall handlers
u64 sys_write(u32 fd, const char *buffer, u32 count);
void sys_exit(u32 exit_code);
void sys_yield(void);
u32 sys_getpid(void);
void sys_sleep(u32 milliseconds);

// Initialize syscall system
void syscall_init(void);

#endif
