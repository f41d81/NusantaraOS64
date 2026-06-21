#ifndef NUSANTARA64_KEYBOARD_H
#define NUSANTARA64_KEYBOARD_H

#include "types.h"

typedef struct
{
    u16 scancode;
    char ascii;
} KeyEvent;

// Old polling API (still works, can block if no events)
KeyEvent keyboard_read_key();
char keyboard_getchar();
void keyboard_readline(char *buffer, int max_len);

// New interrupt-driven API
void keyboard_init(void);           // Initialize keyboard IRQ1 handler
int keyboard_event_available(void); // Check if event in buffer
KeyEvent keyboard_read_event(void); // Read event from buffer (non-blocking)

#endif
