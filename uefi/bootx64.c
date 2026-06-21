typedef unsigned long long UINTN;
typedef unsigned long long UINT64;
typedef unsigned int UINT32;
typedef unsigned short UINT16;
typedef unsigned short CHAR16;
typedef unsigned char UINT8;
typedef unsigned char BOOLEAN;
typedef void VOID;

typedef UINTN EFI_STATUS;
typedef VOID* EFI_HANDLE;
typedef VOID* EFI_EVENT;

#define EFI_SUCCESS 0
#define EFI_NOT_READY 0x8000000000000006ULL
#define EFIAPI __attribute__((ms_abi))

typedef struct {
    UINT16 ScanCode;
    CHAR16 UnicodeChar;
} EFI_INPUT_KEY;

typedef struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL EFI_SIMPLE_TEXT_INPUT_PROTOCOL;
typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
typedef struct EFI_RUNTIME_SERVICES EFI_RUNTIME_SERVICES;
typedef struct EFI_BOOT_SERVICES EFI_BOOT_SERVICES;
typedef struct EFI_CONFIGURATION_TABLE EFI_CONFIGURATION_TABLE;

typedef struct {
    UINT64 Signature;
    UINT32 Revision;
    UINT32 HeaderSize;
    UINT32 CRC32;
    UINT32 Reserved;
} EFI_TABLE_HEADER;

struct EFI_SIMPLE_TEXT_INPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(EFI_SIMPLE_TEXT_INPUT_PROTOCOL* This, BOOLEAN ExtendedVerification);
    EFI_STATUS (EFIAPI *ReadKeyStroke)(EFI_SIMPLE_TEXT_INPUT_PROTOCOL* This, EFI_INPUT_KEY* Key);
    EFI_EVENT WaitForKey;
};

struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    EFI_STATUS (EFIAPI *Reset)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, BOOLEAN ExtendedVerification);
    EFI_STATUS (EFIAPI *OutputString)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, CHAR16* String);
    EFI_STATUS (EFIAPI *TestString)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, CHAR16* String);
    EFI_STATUS (EFIAPI *QueryMode)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, UINTN ModeNumber, UINTN* Columns, UINTN* Rows);
    EFI_STATUS (EFIAPI *SetMode)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, UINTN ModeNumber);
    EFI_STATUS (EFIAPI *SetAttribute)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, UINTN Attribute);
    EFI_STATUS (EFIAPI *ClearScreen)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This);
    EFI_STATUS (EFIAPI *SetCursorPosition)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, UINTN Column, UINTN Row);
    EFI_STATUS (EFIAPI *EnableCursor)(EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, BOOLEAN Visible);
};

struct EFI_BOOT_SERVICES {
    EFI_TABLE_HEADER Hdr;
    VOID* RaiseTPL;
    VOID* RestoreTPL;
    VOID* AllocatePages;
    VOID* FreePages;
    VOID* GetMemoryMap;
    VOID* AllocatePool;
    VOID* FreePool;
    VOID* CreateEvent;
    VOID* SetTimer;
    EFI_STATUS (EFIAPI *WaitForEvent)(UINTN NumberOfEvents, EFI_EVENT* Event, UINTN* Index);
};

typedef struct {
    EFI_TABLE_HEADER Hdr;
    CHAR16* FirmwareVendor;
    UINT32 FirmwareRevision;
    EFI_HANDLE ConsoleInHandle;
    EFI_SIMPLE_TEXT_INPUT_PROTOCOL* ConIn;
    EFI_HANDLE ConsoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* ConOut;
    EFI_HANDLE StandardErrorHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* StdErr;
    EFI_RUNTIME_SERVICES* RuntimeServices;
    EFI_BOOT_SERVICES* BootServices;
    UINTN NumberOfTableEntries;
    EFI_CONFIGURATION_TABLE* ConfigurationTable;
} EFI_SYSTEM_TABLE;

static EFI_SYSTEM_TABLE* ST;
static CHAR16 saved_note[128];
static int note_exists = 0;

static void print(CHAR16* text) {
    ST->ConOut->OutputString(ST->ConOut, text);
}

static void println(CHAR16* text) {
    print(text);
    print(L"\r\n");
}

static int str_equal(const CHAR16* a, const CHAR16* b) {
    while (*a && *b) {
        if (*a != *b) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

static int str_len(const CHAR16* text) {
    int len = 0;
    while (text[len] != 0) len++;
    return len;
}

static void str_copy(CHAR16* dst, const CHAR16* src, UINTN max_len) {
    UINTN i = 0;
    while (src[i] && i < max_len - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

static EFI_INPUT_KEY read_key() {
    EFI_INPUT_KEY key;

    while (1) {
        if (ST->ConIn->ReadKeyStroke(ST->ConIn, &key) == EFI_SUCCESS) {
            return key;
        }
    }
}

static void read_line(CHAR16* buffer, UINTN max_len) {
    UINTN pos = 0;

    while (1) {
        EFI_INPUT_KEY key = read_key();
        CHAR16 c = key.UnicodeChar;

        if (c == L'\r' || c == L'\n') {
            buffer[pos] = 0;
            print(L"\r\n");
            return;
        }

        if (c == L'\b') {
            if (pos > 0) {
                pos--;
                print(L"\b \b");
            }
            continue;
        }

        if (c >= 32 && c < 127 && pos < max_len - 1) {
            CHAR16 out[2];
            buffer[pos++] = c;
            out[0] = c;
            out[1] = 0;
            print(out);
        }
    }
}

static void print_number(int value) {
    CHAR16 buffer[12];
    int pos = 0;

    if (value == 0) {
        print(L"0");
        return;
    }

    while (value > 0 && pos < 11) {
        buffer[pos++] = (CHAR16)(L'0' + (value % 10));
        value /= 10;
    }

    while (pos > 0) {
        CHAR16 out[2];
        out[0] = buffer[--pos];
        out[1] = 0;
        print(out);
    }
}

static void welcome() {
    ST->ConOut->ClearScreen(ST->ConOut);
    println(L"NusantaraOS UEFI v1.0");
    println(L"Boot mode : UEFI x86_64");
    println(L"Target    : Laptop modern dengan FAT32 USB");
    println(L"");
    println(L"Ketik 'bantuan' untuk daftar perintah.");
    println(L"");
}

static void cmd_bantuan() {
    println(L"");
    println(L"===================================");
    println(L"   DAFTAR PERINTAH NUSANTARAOS");
    println(L"===================================");
    println(L"  bantuan  - tampilkan daftar ini");
    println(L"  tentang   - info sistem operasi");
    println(L"  bersih    - bersihkan layar");
    println(L"  halo      - sapa sistem");
    println(L"  appku     - jalankan aplikasi native UEFI");
    println(L"  typing    - latihan mengetik");
    println(L"  notes     - catatan sementara RAM");
    println(L"  sysinfo   - info sistem dan boot");
    println(L"  keytest   - debug input keyboard");
    println(L"  reboot    - keluar dari aplikasi UEFI");
    println(L"===================================");
    println(L"");
}

static void cmd_tentang() {
    println(L"");
    println(L"  NusantaraOS UEFI v1.0");
    println(L"  Arsitektur  : x86_64 UEFI");
    println(L"  Bootloader  : EFI/BOOT/BOOTX64.EFI");
    println(L"  Console     : UEFI Simple Text");
    println(L"  Dibuat oleh : Kamu! :)");
    println(L"");
}

static void appku() {
    CHAR16 nama[64];
    CHAR16 catatan[128];

    ST->ConOut->ClearScreen(ST->ConOut);
    println(L"========================================");
    println(L"  APPKU - Aplikasi Native NusantaraOS");
    println(L"========================================");
    println(L"");

    print(L"Nama kamu        : ");
    read_line(nama, 64);
    print(L"Catatan hari ini : ");
    read_line(catatan, 128);

    println(L"");
    println(L"Output dari aplikasi:");
    print(L"- Halo, ");
    print(nama);
    println(L". App ini berjalan dari BOOTX64.EFI.");
    print(L"- Panjang catatan: ");
    print_number(str_len(catatan));
    println(L" karakter.");
    print(L"- Catatan: ");
    println(catatan);

    println(L"");
    print(L"Tekan Enter untuk kembali ke shell...");
    read_line(catatan, 2);
    welcome();
}

static void app_typing() {
    CHAR16 input[128];
    CHAR16* target = L"nusantara os siap booting";
    int benar = 0;
    int salah = 0;
    int total;
    int target_len;
    int i;

    ST->ConOut->ClearScreen(ST->ConOut);
    println(L"========================================");
    println(L"  TYPING - Latihan Mengetik");
    println(L"========================================");
    println(L"");
    println(L"Ketik ulang kalimat ini:");
    println(target);
    println(L"");
    print(L"Input: ");
    read_line(input, 128);

    total = str_len(input);
    target_len = str_len(target);
    for (i = 0; i < total; i++) {
        if (i < target_len && input[i] == target[i]) {
            benar++;
        } else {
            salah++;
        }
    }

    println(L"");
    println(L"Hasil latihan:");
    print(L"- Benar       : ");
    print_number(benar);
    println(L"");
    print(L"- Salah       : ");
    print_number(salah);
    println(L"");
    print(L"- Total input : ");
    print_number(total);
    println(L"");
    print(L"- Target      : ");
    print_number(target_len);
    println(L" karakter");
    println(L"");
    print(L"Tekan Enter untuk kembali...");
    read_line(input, 2);
    welcome();
}

static void app_notes() {
    CHAR16 pilihan[8];
    CHAR16 input[128];

    while (1) {
        ST->ConOut->ClearScreen(ST->ConOut);
        println(L"========================================");
        println(L"  NOTES - Catatan Sementara RAM");
        println(L"========================================");
        println(L"");
        println(L"1. Lihat catatan");
        println(L"2. Ubah catatan");
        println(L"3. Hapus catatan");
        println(L"4. Kembali");
        print(L"\r\nPilih: ");
        read_line(pilihan, 8);

        if (str_equal(pilihan, L"1")) {
            println(L"");
            if (note_exists) {
                print(L"Catatan: ");
                println(saved_note);
            } else {
                println(L"Belum ada catatan.");
            }
            print(L"\r\nTekan Enter untuk kembali...");
            read_line(input, 2);
        } else if (str_equal(pilihan, L"2")) {
            print(L"\r\nCatatan baru: ");
            read_line(input, 128);
            str_copy(saved_note, input, 128);
            note_exists = saved_note[0] != 0;
            println(L"\r\nCatatan disimpan di RAM.");
            print(L"\r\nTekan Enter untuk kembali...");
            read_line(input, 2);
        } else if (str_equal(pilihan, L"3")) {
            saved_note[0] = 0;
            note_exists = 0;
            println(L"\r\nCatatan dihapus.");
            print(L"\r\nTekan Enter untuk kembali...");
            read_line(input, 2);
        } else if (str_equal(pilihan, L"4")) {
            welcome();
            return;
        }
    }
}

static void app_sysinfo() {
    println(L"");
    println(L"  NusantaraOS UEFI v1.0");
    println(L"  Boot mode : UEFI");
    println(L"  Arch      : x86_64");
    println(L"  Console   : UEFI Simple Text");
    println(L"  Apps      : typing, notes, sysinfo, keytest");
    println(L"");
}

static void app_keytest() {
    EFI_INPUT_KEY key;

    ST->ConOut->ClearScreen(ST->ConOut);
    println(L"========================================");
    println(L"  KEYTEST - Debug Keyboard UEFI");
    println(L"========================================");
    println(L"");
    println(L"Tekan tombol untuk melihat UnicodeChar dan ScanCode.");
    println(L"Tekan Enter untuk keluar.");
    println(L"");

    while (1) {
        key = read_key();
        if (key.UnicodeChar == L'\r' || key.UnicodeChar == L'\n') {
            welcome();
            return;
        }

        print(L"scan=");
        print_number((int)key.ScanCode);
        print(L" char=");
        if (key.UnicodeChar >= 32 && key.UnicodeChar < 127) {
            CHAR16 out[2];
            out[0] = key.UnicodeChar;
            out[1] = 0;
            print(out);
        } else {
            print(L"[none]");
        }
        println(L"");
    }
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle,
                    EFI_SYSTEM_TABLE* SystemTable) {
    CHAR16 input[128];
    (void)ImageHandle;

    ST = SystemTable;
    ST->ConOut->Reset(ST->ConOut, 0);
    ST->ConIn->Reset(ST->ConIn, 0);

    welcome();

    /* ── SHELL LOOP ──────────────────────────────── */
    while (1) {
        print(L"NusantaraOS> ");
        read_line(input, 128);

        if (str_equal(input, L"bantuan")) {
            cmd_bantuan();
        } else if (str_equal(input, L"tentang")) {
            cmd_tentang();
        } else if (str_equal(input, L"bersih")) {
            welcome();
        } else if (str_equal(input, L"halo")) {
            println(L"");
            println(L"  Halo! NusantaraOS UEFI siap melayani.");
            println(L"");
        } else if (str_equal(input, L"appku")) {
            appku();
        } else if (str_equal(input, L"typing")) {
            app_typing();
        } else if (str_equal(input, L"notes")) {
            app_notes();
        } else if (str_equal(input, L"sysinfo")) {
            app_sysinfo();
        } else if (str_equal(input, L"keytest")) {
            app_keytest();
        } else if (str_equal(input, L"reboot")) {
            println(L"Keluar dari NusantaraOS UEFI...");
            return EFI_SUCCESS;
        } else if (input[0] == 0) {
            /* kosong, abaikan */
        } else {
            print(L"[!] Perintah tidak dikenal: ");
            println(input);
            println(L"Ketik 'bantuan' untuk bantuan.");
        }
    }
}
