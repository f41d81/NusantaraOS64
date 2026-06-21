#include "shell.h"
#include "vga.h"
#include "keyboard.h"
#include "app.h"

typedef void (*MenuAction)(void);

typedef struct {
    const char* title;
    const char* desc;
    MenuAction action;
} MenuItem;

static void reboot(void);
static void halt(void);
static void show_help(void);
static void show_about(void);
static void show_halo(void);

static const MenuItem menu_items[] = {
    {"appku", "Aplikasi native sederhana", app_run},
    {"typing", "Latihan mengetik kalimat pendek", app_typing},
    {"notes", "Catatan sementara yang tinggal di RAM", app_notes},
    {"sysinfo", "Informasi boot dan sistem", app_sysinfo},
    {"keytest", "Debug tombol dan scancode", app_keytest},
    {"halo", "Sapa singkat dari sistem", show_halo},
    {"bantuan", "Panduan navigasi dan penggunaan", show_help},
    {"tentang", "Informasi ringkas NusantaraOS", show_about},
    {"reboot", "Restart mesin dari kernel", reboot},
    {"halt", "Hentikan CPU setelah ini", halt},
};

static int menu_count(void) {
    return (int)(sizeof(menu_items) / sizeof(menu_items[0]));
}

static void draw_menu(int selected) {
    int i;

    vga_clear();
    vga_print_colored("NUSANTARAOS\n", VGA_LGREEN, VGA_BLACK);
    vga_print_colored("Ventoy-style boot menu\n", VGA_WHITE, VGA_BLACK);
    vga_print_colored("Gunakan panah atas/bawah atau W/S, lalu Enter.\n\n", VGA_GREY, VGA_BLACK);

    vga_print_colored("PILIH APLIKASI\n", VGA_LCYAN, VGA_BLACK);
    vga_print_colored("------------------------------\n", VGA_LCYAN, VGA_BLACK);

    for (i = 0; i < menu_count(); i++) {
        if (i == selected) {
            vga_print_colored("> ", VGA_YELLOW, VGA_BLACK);
            vga_print_colored(menu_items[i].title, VGA_YELLOW, VGA_BLACK);
        } else {
            vga_print_colored("  ", VGA_GREY, VGA_BLACK);
            vga_print_colored(menu_items[i].title, VGA_GREY, VGA_BLACK);
        }
        vga_print_colored("  - ", VGA_GREY, VGA_BLACK);
        vga_print_colored(menu_items[i].desc, VGA_WHITE, VGA_BLACK);
        vga_println("");
    }

    vga_println("");
    vga_print_colored("Pilihan : ", VGA_LCYAN, VGA_BLACK);
    vga_print_colored(menu_items[selected].title, VGA_WHITE, VGA_BLACK);
    vga_println("");
    vga_print_colored("Deskripsi: ", VGA_LCYAN, VGA_BLACK);
    vga_print_colored(menu_items[selected].desc, VGA_WHITE, VGA_BLACK);
    vga_println("");
    vga_println("");
    vga_print_colored("Enter = buka   Esc = reboot   H = halo", VGA_GREY, VGA_BLACK);
}

static void pause_enter(const char* text) {
    char tmp[2];
    vga_print(text);
    keyboard_readline(tmp, 2);
}

static void show_help(void) {
    vga_clear();
    vga_print_colored("BANTUAN NUSANTARAOS\n", VGA_LGREEN, VGA_BLACK);
    vga_print_colored("Navigasi menu:\n", VGA_WHITE, VGA_BLACK);
    vga_println("- Panah atas/bawah atau W/S untuk pindah");
    vga_println("- Enter untuk membuka pilihan");
    vga_println("- Esc untuk reboot cepat");
    vga_println("");
    vga_println("Isi menu:");
    vga_println("- appku   : aplikasi native sederhana");
    vga_println("- typing  : latihan mengetik");
    vga_println("- notes   : catatan RAM sementara");
    vga_println("- sysinfo : info boot dan sistem");
    vga_println("- keytest : debug tombol PS/2");
    vga_println("- halo    : sapaan sistem");
    vga_println("- tentang : info ringkas OS");
    vga_println("- reboot  : restart kernel");
    vga_println("- halt    : hentikan CPU");
    pause_enter("Tekan Enter untuk kembali...");
}

static void show_about(void) {
    vga_clear();
    vga_print_colored("TENTANG NUSANTARAOS\n", VGA_LGREEN, VGA_BLACK);
    vga_println("");
    vga_print_colored("  NusantaraOS v1.0\n", VGA_YELLOW, VGA_BLACK);
    vga_print_colored("  Arsitektur  : x86 32-bit\n", VGA_WHITE, VGA_BLACK);
    vga_print_colored("  Kernel      : Custom C\n", VGA_WHITE, VGA_BLACK);
    vga_print_colored("  Bootloader  : NASM MBR\n", VGA_WHITE, VGA_BLACK);
    vga_print_colored("  Target CPU  : AMD Ryzen\n", VGA_WHITE, VGA_BLACK);
    vga_print_colored("  Dibuat oleh : Kamu! :)\n", VGA_LCYAN, VGA_BLACK);
    pause_enter("Tekan Enter untuk kembali...");
}

static void show_halo(void) {
    vga_clear();
    vga_print_colored("HALO\n", VGA_LGREEN, VGA_BLACK);
    vga_print_colored("Halo! NusantaraOS siap melayani.\n\n", VGA_PINK, VGA_BLACK);
    pause_enter("Tekan Enter untuk kembali...");
}

static void reboot(void) {
    unsigned char tmp;
    vga_print_colored("\nMerestart sistem...\n", VGA_RED, VGA_BLACK);
    __asm__ volatile ("cli");
    do {
        __asm__ volatile ("inb $0x64, %0" : "=a"(tmp));
        if (tmp & 1) {
            __asm__ volatile ("inb $0x60, %0" : "=a"(tmp));
        }
    } while (tmp & 2);
    __asm__ volatile ("outb %0, $0x64" :: "a"((unsigned char)0xFE));
    while (1) __asm__ volatile ("hlt");
}

static void halt(void) {
    vga_clear();
    vga_print_colored("CPU dihentikan.\n", VGA_RED, VGA_BLACK);
    __asm__ volatile ("cli");
    while (1) __asm__ volatile ("hlt");
}

void shell_run(void) {
    int selected = 0;

    draw_menu(selected);
    while (1) {
        keyboard_key key = keyboard_read_key();

        if (key.ascii == '\n') {
            menu_items[selected].action();
            draw_menu(selected);
            continue;
        }

        if (key.ascii == 27) {
            reboot();
        }

        if (key.scancode == 0xE048 || key.ascii == 'w' || key.ascii == 'W') {
            selected--;
            if (selected < 0) selected = menu_count() - 1;
            draw_menu(selected);
            continue;
        }

        if (key.scancode == 0xE050 || key.ascii == 's' || key.ascii == 'S') {
            selected++;
            if (selected >= menu_count()) selected = 0;
            draw_menu(selected);
            continue;
        }

        if (key.ascii == 'h' || key.ascii == 'H') {
            show_halo();
            draw_menu(selected);
            continue;
        }
    }
}
