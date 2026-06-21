#ifndef NUSANTARA64_CONSOLE_H
#define NUSANTARA64_CONSOLE_H

#include "types.h"

void console_init(BootInfo *boot_info);
void console_clear();
void console_putchar(char c);
void console_print(const char *text);
void console_println(const char *text);
void console_print_number(u64 value);
void console_print_hex(u64 value);
void console_set_color(u32 color);
BootInfo *console_boot_info();

// Raw serial helpers (direct COM1 writes)
void serial_write_string_raw(const char *s);
void serial_write_hex_raw(u64 value);

#endif
