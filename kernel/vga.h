#ifndef VGA_H
#define VGA_H

/* Warna teks VGA */
typedef enum {
    VGA_BLACK = 0, VGA_BLUE,    VGA_GREEN,  VGA_CYAN,
    VGA_RED,       VGA_MAGENTA, VGA_BROWN,  VGA_GREY,
    VGA_DARK_GREY, VGA_LBLUE,   VGA_LGREEN, VGA_LCYAN,
    VGA_LRED,      VGA_PINK,    VGA_YELLOW, VGA_WHITE
} vga_color;

void vga_init();
void vga_clear();
void vga_putchar(char c);
void vga_print(const char* str);
void vga_println(const char* str);
void vga_set_color(vga_color fg, vga_color bg);
void vga_print_colored(const char* str, vga_color fg, vga_color bg);

#endif