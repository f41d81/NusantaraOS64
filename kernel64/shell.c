#include "shell.h"
#include "console.h"
#include "keyboard.h"
#include "apps.h"

typedef void (*MenuAction)(void);

typedef struct
{
    const char *title;
    const char *desc;
    MenuAction action;
} MenuItem;

static void reboot(void);
static void halt(void);
static void show_help(void);
static void show_halo(void);

static const MenuItem menu_items[] = {
    {"typing", "Latihan mengetik kalimat pendek", app_typing},
    {"notes", "Catatan sementara yang tinggal di RAM", app_notes},
    {"sysinfo", "Informasi boot, memory map, dan heap", app_sysinfo},
    {"keytest", "Debug tombol dan scancode PS/2", app_keytest},
    {"timer", "Test PIT timer 1000 Hz", app_timer_test},
    {"paging", "Test virtual memory + page tables", app_paging_test},
    {"kbd_irq", "Test keyboard IRQ1 interrupt-driven", app_keyboard_irq_test},
    {"halo", "Sapa singkat dari sistem", show_halo},
    {"bantuan", "Petunjuk navigasi dan penggunaan", show_help},
    {"reboot", "Restart mesin dari kernel", reboot},
    {"halt", "Hentikan CPU setelah ini", halt},
};

static int menu_count(void)
{
    return (int)(sizeof(menu_items) / sizeof(menu_items[0]));
}

static void print_line(const char *text)
{
    console_println(text);
}

static void draw_menu(int selected)
{
    int i;

    console_clear();
    console_set_color(0x0000FF80);
    print_line("NUSANTARAOS64");
    console_set_color(0x00E8E8E8);
    print_line("Ventoy-style boot menu");
    print_line("Gunakan panah atas/bawah atau W/S, lalu Enter.");
    print_line("");

    console_set_color(0x0000FFFF);
    print_line("PILIH APLIKASI");
    print_line("----------------------------------------");

    for (i = 0; i < menu_count(); i++)
    {
        if (i == selected)
        {
            console_set_color(0x00FFFF00);
            console_print("> ");
        }
        else
        {
            console_set_color(0x00A0A0A0);
            console_print("  ");
        }

        console_print(menu_items[i].title);
        console_print("  - ");
        console_println(menu_items[i].desc);
    }

    console_println("");
    console_set_color(0x0000FFFF);
    console_print("Pilihan : ");
    console_set_color(0x00E8E8E8);
    console_println(menu_items[selected].title);
    console_set_color(0x0000FFFF);
    console_print("Deskripsi: ");
    console_set_color(0x00E8E8E8);
    console_println(menu_items[selected].desc);
    print_line("");
    console_set_color(0x00A0A0A0);
    print_line("Enter = buka   Esc = reboot   H = halo");
}

static void pause_enter(const char *text)
{
    char tmp[2];
    console_print(text);
    keyboard_readline(tmp, 2);
}

static void show_help(void)
{
    console_clear();
    console_set_color(0x0000FF80);
    print_line("BANTUAN NUSANTARAOS64");
    console_set_color(0x00E8E8E8);
    print_line("Navigasi menu:");
    print_line("- Panah atas/bawah atau W/S untuk pindah");
    print_line("- Enter untuk membuka pilihan");
    print_line("- Esc untuk reboot cepat");
    print_line("");
    print_line("Isi menu:");
    print_line("- typing  : latihan mengetik");
    print_line("- notes   : catatan RAM sementara");
    print_line("- sysinfo : info boot dan memory");
    print_line("- keytest : debug tombol PS/2");
    print_line("- halo    : sapaan sistem");
    print_line("- reboot  : restart kernel");
    print_line("- halt    : hentikan CPU");
    pause_enter("Tekan Enter untuk kembali...");
}

static void show_halo(void)
{
    console_clear();
    console_set_color(0x0000FF80);
    print_line("HALO");
    console_set_color(0x00E8E8E8);
    print_line("Halo! NusantaraOS64 siap melayani.");
    print_line("");
    pause_enter("Tekan Enter untuk kembali...");
}

static void reboot(void)
{
    unsigned char tmp;
    __asm__ volatile("cli");
    do
    {
        __asm__ volatile("inb $0x64, %0" : "=a"(tmp));
        if (tmp & 1)
            __asm__ volatile("inb $0x60, %0" : "=a"(tmp));
    } while (tmp & 2);
    __asm__ volatile("outb %0, $0x64" ::"a"((unsigned char)0xFE));
    while (1)
        __asm__ volatile("hlt");
}

static void halt(void)
{
    console_clear();
    console_set_color(0x00FF8080);
    print_line("CPU dihentikan.");
    __asm__ volatile("cli");
    while (1)
        __asm__ volatile("hlt");
}

void shell_run(void)
{
    int selected = 0;

    draw_menu(selected);
    while (1)
    {
        KeyEvent key = keyboard_read_key();

        if (key.ascii == '\n')
        {
            menu_items[selected].action();
            draw_menu(selected);
            continue;
        }

        if (key.ascii == 27)
        {
            reboot();
        }

        if (key.scancode == 0xE048 || key.ascii == 'w' || key.ascii == 'W')
        {
            selected--;
            if (selected < 0)
                selected = menu_count() - 1;
            draw_menu(selected);
            continue;
        }

        if (key.scancode == 0xE050 || key.ascii == 's' || key.ascii == 'S')
        {
            selected++;
            if (selected >= menu_count())
                selected = 0;
            draw_menu(selected);
            continue;
        }

        if (key.ascii == 'h' || key.ascii == 'H')
        {
            show_halo();
            draw_menu(selected);
            continue;
        }
    }
}
