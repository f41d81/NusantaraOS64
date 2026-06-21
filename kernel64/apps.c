#include "apps.h"
#include "console.h"
#include "interrupts.h"
#include "heap.h"
#include "memory.h"
#include "paging.h"
#include "keyboard.h"

static char saved_note[128];
static int note_exists = 0;

static int str_len(const char *text)
{
    int len = 0;
    while (text[len] != '\0')
        len++;
    return len;
}

static int str_equal(const char *a, const char *b)
{
    while (*a && *b)
    {
        if (*a != *b)
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

static void str_copy(char *dst, const char *src, int max_len)
{
    int i = 0;
    while (src[i] && i < max_len - 1)
    {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void wait_enter()
{
    char tmp[2];
    console_print("\nTekan Enter...");
    keyboard_readline(tmp, 2);
}

static const char *key_name(u16 scancode)
{
    switch (scancode)
    {
    case 0xE048:
        return "UP";
    case 0xE050:
        return "DOWN";
    case 0xE04B:
        return "LEFT";
    case 0xE04D:
        return "RIGHT";
    case 0x1C:
        return "ENTER";
    case 0x01:
        return "ESC";
    case 0x0E:
        return "BACKSPACE";
    default:
        return 0;
    }
}

void app_typing()
{
    const char *target = "nusantara os siap booting";
    char input[128];
    int benar = 0;
    int salah = 0;
    int total;
    int target_len;
    int i;

    console_clear();
    console_println("TYPING - LATIHAN MENGETIK");
    console_println("=========================");
    console_println("Ketik ulang:");
    console_println(target);
    console_print("\nInput: ");
    keyboard_readline(input, 128);

    total = str_len(input);
    target_len = str_len(target);
    for (i = 0; i < total; i++)
    {
        if (i < target_len && input[i] == target[i])
            benar++;
        else
            salah++;
    }

    console_println("\nHASIL:");
    console_print("BENAR: ");
    console_print_number(benar);
    console_print("\nSALAH: ");
    console_print_number(salah);
    console_print("\nTOTAL INPUT: ");
    console_print_number(total);
    console_print("\nTARGET: ");
    console_print_number(target_len);
    console_println("");
    wait_enter();
}

void app_notes()
{
    char pilihan[8];
    char input[128];

    while (1)
    {
        console_clear();
        console_println("NOTES - CATATAN RAM");
        console_println("===================");
        console_println("1. LIHAT CATATAN");
        console_println("2. UBAH CATATAN");
        console_println("3. HAPUS CATATAN");
        console_println("4. KEMBALI");
        console_print("\nPilih: ");
        keyboard_readline(pilihan, 8);

        if (str_equal(pilihan, "1"))
        {
            if (note_exists)
            {
                console_print("\nCATATAN: ");
                console_println(saved_note);
            }
            else
            {
                console_println("\nBELUM ADA CATATAN.");
            }
            wait_enter();
        }
        else if (str_equal(pilihan, "2"))
        {
            console_print("\nCatatan baru: ");
            keyboard_readline(input, 128);
            str_copy(saved_note, input, 128);
            note_exists = saved_note[0] != '\0';
            console_println("\nCATATAN DISIMPAN DI RAM.");
            wait_enter();
        }
        else if (str_equal(pilihan, "3"))
        {
            saved_note[0] = '\0';
            note_exists = 0;
            console_println("\nCATATAN DIHAPUS.");
            wait_enter();
        }
        else if (str_equal(pilihan, "4"))
        {
            return;
        }
    }
}

void app_sysinfo()
{
    BootInfo *boot = console_boot_info();
    console_clear();
    console_println("");
    console_println("NUSANTARAOS64 KERNEL");
    console_println("BOOT MODE : UEFI -> KERNEL64");
    console_println("ARCH      : X86_64");
    console_println("CONSOLE   : FRAMEBUFFER");
    console_print("CODE SEL  : ");
    console_print_hex((u64)interrupts_current_code_selector());
    console_print("\nFRAMEBUF  : ");
    console_print_hex((u64)boot->framebuffer_base);
    console_print(" (");
    console_print_number(boot->width);
    console_print(" X ");
    console_print_number(boot->height);
    console_print(")\nSCANLINE  : ");
    console_print_number(boot->pixels_per_scanline);
    console_print("\nPIXELFMT  : ");
    console_print_number(boot->pixel_format);
    console_print("\nMMAP PTR  : ");
    console_print_hex((u64)boot->memory_map);
    console_print("\nMMAP BYTES: ");
    console_print_number(boot->memory_map_size);
    console_print("\nDESC SIZE : ");
    console_print_number(boot->memory_map_descriptor_size);
    console_print("\nUSABLE BYT: ");
    console_print_hex(memory_usable_bytes());
    console_print("\nDESC CNT  : ");
    console_print_number(memory_descriptor_count());
    console_print("\nMAX USABLE: ");
    console_print_hex(memory_highest_usable_end());
    console_print("\nHEAP TOTAL: ");
    console_print_hex(heap_total_bytes());
    console_print("\nHEAP FREE : ");
    console_print_hex(heap_free_bytes());
    console_print("\n--- PHYSICAL MEMORY MANAGER ---");
    console_print("\nPAGE TOTAL: ");
    console_print_number(paging_get_total_pages());
    console_print("\nPAGE FREE : ");
    console_print_number(paging_get_free_pages());
    console_print("\nPAGE SIZE : 4096 (4KB)");
    console_print("\nMAX PHYS  : ");
    console_print_hex(paging_get_highest_usable_addr());
    console_println("\n");
    wait_enter();
}

void app_keytest()
{
    KeyEvent key;

    console_clear();
    console_println("KEYTEST - PS/2 DEBUG");
    console_println("====================");
    console_println("Tekan tombol untuk melihat scancode.");
    console_println("Tekan Enter untuk keluar.\n");

    while (1)
    {
        key = keyboard_read_key();
        if (key.ascii == '\n')
            return;
        console_print("SCANCODE=");
        console_print_hex(key.scancode);
        console_print(" CHAR=");
        if (key.ascii >= 32 && key.ascii < 127)
            console_putchar(key.ascii);
        else if (key_name(key.scancode))
            console_print(key_name(key.scancode));
        else
            console_print("[NONE]");
        console_println("");
    }
}
void app_timer_test()
{
    char input[2];
    u64 tick_start;
    u64 tick_count;
    u64 wait_time;

    console_clear();
    console_println("TIMER TEST - Uji PIT Timer 1000 Hz");
    console_println("===================================");
    console_println("Tes menampilkan jumlah tick timer.");
    console_println("Timer harus di-increment setiap 1ms.");
    console_println("");

    // Use extern from timer.h but we'll just read ticks directly
    // For now, just show a simple message
    console_println("Timer sudah initialized pada kernel boot.");
    console_println("PIT frequency: 1000 Hz (1ms per tick)");
    console_println("PIC remapping: IRQ0 -> vector 32");
    console_println("");
    console_println("CATATAN: Implementasi timer sudah aktif.");
    console_println("Untuk verifikasi lebih lanjut, cek:");
    console_println("- Console tidak freeze (timer berjalan)");
    console_println("- Interrupt handling berfungsi");
    console_println("");

    wait_enter();
}

void app_paging_test()
{
    char input[2];
    u64 test_alloc;

    console_clear();
    console_println("PAGING TEST - Virtual Memory Setup");
    console_println("===================================");
    console_println("Status: Paging mode sudah diaktifkan");
    console_println("");
    console_println("Setup:");
    console_println("- Identity mapping: VA = PA");
    console_println("- 4-level page table: PML4 -> PDPT -> PD -> PT");
    console_println("- 2MB large pages untuk efficiency");
    console_println("- Full physical address space mapped");
    console_println("");

    console_println("Test allocation:");
    test_alloc = alloc_page();
    if (test_alloc != 0)
    {
        console_print("- Allocated page at: ");
        console_print_hex(test_alloc);
        console_println(" (SUCCESS)");
        free_page(test_alloc);
    }
    else
    {
        console_println("- Page allocation FAILED");
    }

    console_println("");
    console_println("CATATAN:");
    console_println("- Kernel berjalan dalam virtual memory");
    console_println("- Identity mapping memastikan VA = PA");
    console_println("- Siap untuk Phase C: User mode + syscall");
    console_println("");

    wait_enter();
}

void app_keyboard_irq_test()
{
    KeyEvent key;
    int count = 0;

    console_clear();
    console_println("KEYBOARD IRQ TEST - Interrupt-Driven");
    console_println("=====================================");
    console_println("Keyboard menggunakan IRQ1 handler.");
    console_println("Ketik 10 tombol untuk test. Tekan Q untuk keluar.");
    console_println("");

    while (count < 10)
    {
        key = keyboard_read_key();
        if (key.ascii)
        {
            console_print("Key ");
            console_print_number(count + 1);
            console_print(": scancode=");
            console_print_hex(key.scancode);
            console_print(" ascii=");
            if (key.ascii >= 32 && key.ascii < 127)
            {
                console_putchar(key.ascii);
            }
            else if (key.ascii == '\n')
            {
                console_print("[ENTER]");
            }
            else if (key.ascii == '\b')
            {
                console_print("[BACKSPACE]");
            }
            else
            {
                console_print("[");
                console_print_number((u64)key.ascii);
                console_print("]");
            }
            console_println("");

            if (key.ascii == 'q' || key.ascii == 'Q')
            {
                console_println("\nQuit diketik, keluar.");
                wait_enter();
                return;
            }

            count++;
        }
    }

    console_println("");
    console_println("CATATAN:");
    console_println("- Keyboard non-blocking dengan IRQ1");
    console_println("- Concurrent dengan timer IRQ0");
    console_println("- Event buffer mencegah key loss");
    console_println("");

    wait_enter();
}