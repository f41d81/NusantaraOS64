#include "vga.h"

/* VGA text mode: 80 kolom x 25 baris, alamat 0xB8000 */
#define VGA_ADDRESS  0xB8000
#define VGA_WIDTH    80
#define VGA_HEIGHT   25

/* Setiap karakter = 2 byte: [karakter][warna] */
static unsigned short* vga_buffer = (unsigned short*)VGA_ADDRESS;
static int cursor_x = 0;   /* posisi kolom */
static int cursor_y = 0;   /* posisi baris */
static unsigned char current_color = 0x0F; /* putih di hitam */

static void outb(unsigned short port, unsigned char value) {
    __asm__ volatile ("outb %0, %1" :: "a"(value), "Nd"(port));
}

static void update_cursor() {
    unsigned short pos = (unsigned short)(cursor_y * VGA_WIDTH + cursor_x);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (unsigned char)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (unsigned char)((pos >> 8) & 0xFF));
}

/* Buat kode warna VGA dari fg + bg */
static unsigned char make_color(vga_color fg, vga_color bg) {
    return (bg << 4) | fg;
}

/* Set warna aktif */
void vga_set_color(vga_color fg, vga_color bg) {
    current_color = make_color(fg, bg);
}

/* Bersihkan layar */
void vga_clear() {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        vga_buffer[i] = (unsigned short)' ' | 
                        ((unsigned short)current_color << 8);
    }
    cursor_x = 0;
    cursor_y = 0;
    update_cursor();
}

/* Scroll layar ke atas 1 baris */
static void scroll() {
    /* Geser semua baris ke atas */
    for (int y = 0; y < VGA_HEIGHT - 1; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            vga_buffer[y * VGA_WIDTH + x] = 
                vga_buffer[(y+1) * VGA_WIDTH + x];
        }
    }
    /* Baris terakhir dikosongkan */
    for (int x = 0; x < VGA_WIDTH; x++) {
        vga_buffer[(VGA_HEIGHT-1) * VGA_WIDTH + x] = 
            (unsigned short)' ' | ((unsigned short)current_color << 8);
    }
    cursor_y = VGA_HEIGHT - 1;
    update_cursor();
}

/* Tulis 1 karakter ke layar */
void vga_putchar(char c) {
    if (c == '\n') {         /* newline */
        cursor_x = 0;
        cursor_y++;
    } else if (c == '\r') {  /* carriage return */
        cursor_x = 0;
    } else if (c == '\b') {  /* backspace */
        if (cursor_x > 0) cursor_x--;
    } else {
        int idx = cursor_y * VGA_WIDTH + cursor_x;
        vga_buffer[idx] = (unsigned short)c | 
                          ((unsigned short)current_color << 8);
        cursor_x++;
        if (cursor_x >= VGA_WIDTH) {
            cursor_x = 0;
            cursor_y++;
        }
    }
    /* Scroll jika sudah di baris terakhir */
    if (cursor_y >= VGA_HEIGHT) scroll();
    update_cursor();
}

/* Cetak string */
void vga_print(const char* str) {
    while (*str) vga_putchar(*str++);
}

/* Cetak string + newline */
void vga_println(const char* str) {
    vga_print(str);
    vga_putchar('\n');
}

/* Cetak dengan warna tertentu */
void vga_print_colored(const char* str, vga_color fg, vga_color bg) {
    unsigned char old = current_color;
    vga_set_color(fg, bg);
    vga_print(str);
    current_color = old;
}
