#include "keyboard.h"
#include "vga.h"

/* Port keyboard PS/2 */
#define KEYBOARD_PORT 0x60

/* Tabel scan code → karakter ASCII */
static char scancode_map[128] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b',
    '\t','q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,  'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,  '\\','z','x','c','v','b','n','m',',','.','/',
    0,  '*', 0, ' ', 0,
    /* sisa diisi 0 */
};

static int extended_prefix = 0;

/* Baca 1 byte dari port I/O */
static unsigned char inb(unsigned short port) {
    unsigned char result;
    __asm__ volatile ("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

/* Tunggu sampai ada tombol ditekan, return scancode + ASCII. */
keyboard_key keyboard_read_key() {
    unsigned char scan;
    keyboard_key key;

    while (1) {
        /* Tunggu keyboard buffer ada isinya */
        while (!(inb(0x64) & 1));
        scan = inb(KEYBOARD_PORT);
        if (scan == 0xE0) {
            extended_prefix = 1;
            continue;
        }
        /* Bit 7 = key release, kita abaikan */
        if (scan & 0x80) {
            extended_prefix = 0;
            continue;
        }
        if (extended_prefix) {
            key.scancode = (unsigned short)(0xE000 | scan);
        } else {
            key.scancode = scan;
        }
        key.ascii = scancode_map[scan];
        extended_prefix = 0;
        return key;
    }
}

/* Tunggu sampai ada tombol ditekan, return ASCII-nya */
char keyboard_getchar() {
    keyboard_key key;

    while (1) {
        key = keyboard_read_key();
        if (key.ascii) return key.ascii;
    }
}

/* Baca satu baris input (sampai Enter) */
void keyboard_readline(char* buffer, int max_len) {
    int pos = 0;
    char c;
    while (1) {
        c = keyboard_getchar();
        if (c == '\n') {        /* Enter → selesai */
            buffer[pos] = '\0';
            vga_putchar('\n');
            return;
        } else if (c == '\b') { /* Backspace */
            if (pos > 0) {
                pos--;
                vga_putchar('\b');
                vga_putchar(' ');
                vga_putchar('\b');
            }
        } else if (pos < max_len - 1) {
            buffer[pos++] = c;
            vga_putchar(c);     /* echo ke layar */
        }
    }
}
