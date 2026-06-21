#include "vga.h"
#include "keyboard.h"
#include "shell.h"

/* Entry point kernel — dipanggil bootloader */
void kernel_main() {
    /* Init driver */
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_clear();

    /* Jalankan shell */
    shell_run();

    /* Seharusnya tidak pernah sampai sini */
    while(1);
}