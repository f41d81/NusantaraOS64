#ifndef KEYBOARD_H
#define KEYBOARD_H

void keyboard_init();
typedef struct {
    unsigned short scancode;
    char ascii;
} keyboard_key;

keyboard_key keyboard_read_key();
char keyboard_getchar();    /* tunggu 1 tombol */
void keyboard_readline(char* buffer, int max_len); /* baca 1 baris */

#endif
