#include "app.h"
#include "vga.h"
#include "keyboard.h"

static char saved_note[128];
static int note_exists = 0;

static int str_len(const char* text) {
    int len = 0;
    while (text[len] != '\0') len++;
    return len;
}

static int str_equal(const char* a, const char* b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

static void str_copy(char* dst, const char* src, int max_len) {
    int i = 0;
    while (src[i] && i < max_len - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void print_number(int value) {
    char buffer[12];
    int pos = 0;

    if (value == 0) {
        vga_putchar('0');
        return;
    }

    while (value > 0 && pos < 11) {
        buffer[pos++] = (char)('0' + (value % 10));
        value /= 10;
    }

    while (pos > 0) {
        vga_putchar(buffer[--pos]);
    }
}

static void wait_enter() {
    char tmp[2];
    vga_print_colored("\nTekan Enter untuk kembali...", VGA_GREY, VGA_BLACK);
    keyboard_readline(tmp, 2);
}

static const char* key_name(unsigned short scancode) {
    switch (scancode) {
        case 0xE048: return "UP";
        case 0xE050: return "DOWN";
        case 0xE04B: return "LEFT";
        case 0xE04D: return "RIGHT";
        case 0x01: return "ESC";
        case 0x1C: return "ENTER";
        case 0x0E: return "BACKSPACE";
        default: return 0;
    }
}

void app_run() {
    char nama[64];
    char catatan[128];
    int panjang_catatan;

    vga_clear();
    vga_print_colored("========================================\n", VGA_LCYAN, VGA_BLACK);
    vga_print_colored("  APPKU - Aplikasi Native NusantaraOS\n", VGA_YELLOW, VGA_BLACK);
    vga_print_colored("========================================\n\n", VGA_LCYAN, VGA_BLACK);

    vga_print("Nama kamu    : ");
    keyboard_readline(nama, 64);

    vga_print("Catatan hari ini: ");
    keyboard_readline(catatan, 128);

    panjang_catatan = str_len(catatan);

    vga_println("");
    vga_print_colored("Output dari aplikasi:\n", VGA_LGREEN, VGA_BLACK);
    vga_print_colored("- Halo, ", VGA_WHITE, VGA_BLACK);
    vga_print_colored(nama, VGA_YELLOW, VGA_BLACK);
    vga_print_colored(". App ini berjalan langsung di NusantaraOS.\n", VGA_WHITE, VGA_BLACK);

    vga_print_colored("- Panjang catatan: ", VGA_WHITE, VGA_BLACK);
    print_number(panjang_catatan);
    vga_print_colored(" karakter.\n", VGA_WHITE, VGA_BLACK);

    vga_print_colored("- Catatan: ", VGA_WHITE, VGA_BLACK);
    vga_print_colored(catatan, VGA_LCYAN, VGA_BLACK);
    vga_println("");

    wait_enter();
    vga_clear();
}

void app_typing() {
    const char* target = "nusantara os siap booting";
    char input[128];
    int benar = 0;
    int salah = 0;
    int total;
    int target_len;
    int i;

    vga_clear();
    vga_print_colored("========================================\n", VGA_LCYAN, VGA_BLACK);
    vga_print_colored("  TYPING - Latihan Mengetik\n", VGA_YELLOW, VGA_BLACK);
    vga_print_colored("========================================\n\n", VGA_LCYAN, VGA_BLACK);

    vga_print_colored("Ketik ulang kalimat ini:\n", VGA_LGREEN, VGA_BLACK);
    vga_print_colored(target, VGA_WHITE, VGA_BLACK);
    vga_println("\n");
    vga_print("Input: ");
    keyboard_readline(input, 128);

    total = str_len(input);
    target_len = str_len(target);

    for (i = 0; i < total; i++) {
        if (i < target_len && input[i] == target[i]) {
            benar++;
        } else {
            salah++;
        }
    }

    vga_println("");
    vga_print_colored("Hasil latihan:\n", VGA_LGREEN, VGA_BLACK);
    vga_print("- Benar       : ");
    print_number(benar);
    vga_println("");
    vga_print("- Salah       : ");
    print_number(salah);
    vga_println("");
    vga_print("- Total input : ");
    print_number(total);
    vga_println("");
    vga_print("- Target      : ");
    print_number(target_len);
    vga_println(" karakter");

    wait_enter();
    vga_clear();
}

void app_notes() {
    char pilihan[8];
    char input[128];

    while (1) {
        vga_clear();
        vga_print_colored("========================================\n", VGA_LCYAN, VGA_BLACK);
        vga_print_colored("  NOTES - Catatan Sementara RAM\n", VGA_YELLOW, VGA_BLACK);
        vga_print_colored("========================================\n\n", VGA_LCYAN, VGA_BLACK);
        vga_println("1. Lihat catatan");
        vga_println("2. Ubah catatan");
        vga_println("3. Hapus catatan");
        vga_println("4. Kembali");
        vga_print("\nPilih: ");
        keyboard_readline(pilihan, 8);

        if (str_equal(pilihan, "1")) {
            vga_println("");
            if (note_exists) {
                vga_print_colored("Catatan: ", VGA_LGREEN, VGA_BLACK);
                vga_println(saved_note);
            } else {
                vga_print_colored("Belum ada catatan.\n", VGA_GREY, VGA_BLACK);
            }
            wait_enter();
        } else if (str_equal(pilihan, "2")) {
            vga_print("\nCatatan baru: ");
            keyboard_readline(input, 128);
            str_copy(saved_note, input, 128);
            note_exists = saved_note[0] != '\0';
            vga_print_colored("\nCatatan disimpan di RAM.\n", VGA_LGREEN, VGA_BLACK);
            wait_enter();
        } else if (str_equal(pilihan, "3")) {
            saved_note[0] = '\0';
            note_exists = 0;
            vga_print_colored("\nCatatan dihapus.\n", VGA_YELLOW, VGA_BLACK);
            wait_enter();
        } else if (str_equal(pilihan, "4")) {
            vga_clear();
            return;
        }
    }
}

void app_sysinfo() {
    vga_clear();
    vga_println("");
    vga_print_colored("  NusantaraOS v1.0\n", VGA_YELLOW, VGA_BLACK);
    vga_print_colored("  Boot mode : Legacy BIOS\n", VGA_WHITE, VGA_BLACK);
    vga_print_colored("  Arch      : x86 32-bit\n", VGA_WHITE, VGA_BLACK);
    vga_print_colored("  Console   : VGA Text\n", VGA_WHITE, VGA_BLACK);
    vga_print_colored("  Apps      : typing, notes, sysinfo, keytest\n", VGA_LCYAN, VGA_BLACK);
    vga_println("");
    wait_enter();
}

void app_keytest() {
    keyboard_key key;

    vga_clear();
    vga_print_colored("========================================\n", VGA_LCYAN, VGA_BLACK);
    vga_print_colored("  KEYTEST - Debug Keyboard Legacy\n", VGA_YELLOW, VGA_BLACK);
    vga_print_colored("========================================\n\n", VGA_LCYAN, VGA_BLACK);
    vga_println("Tekan tombol untuk melihat scancode.");
    vga_println("Tekan Enter untuk keluar.\n");

    while (1) {
        key = keyboard_read_key();
        if (key.ascii == '\n') {
            vga_clear();
            return;
        }

        vga_print("scancode=");
        print_number((int)key.scancode);
        vga_print(" char=");
        if (key.ascii >= 32 && key.ascii < 127) {
            vga_putchar(key.ascii);
        } else if (key_name(key.scancode)) {
            vga_print(key_name(key.scancode));
        } else {
            vga_print("[none]");
        }
        vga_println("");
    }
}
