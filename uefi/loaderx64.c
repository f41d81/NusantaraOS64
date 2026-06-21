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
typedef UINT64 EFI_PHYSICAL_ADDRESS;

#define EFIAPI __attribute__((ms_abi))
#define EFI_SUCCESS 0
#define EFI_LOAD_ERROR 1
#define EFI_BUFFER_TOO_SMALL 5
#define EFI_FILE_MODE_READ 0x0000000000000001ULL
#define EFI_OPEN_PROTOCOL_BY_HANDLE_PROTOCOL 0x00000001
#define AllocateAddress 0
#define EfiLoaderData 2

typedef struct {
    UINT32 Data1;
    UINT16 Data2;
    UINT16 Data3;
    UINT8 Data4[8];
} EFI_GUID;

typedef struct {
    UINT64 Signature;
    UINT32 Revision;
    UINT32 HeaderSize;
    UINT32 CRC32;
    UINT32 Reserved;
} EFI_TABLE_HEADER;

typedef struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
typedef struct EFI_BOOT_SERVICES EFI_BOOT_SERVICES;
typedef struct EFI_RUNTIME_SERVICES EFI_RUNTIME_SERVICES;
typedef struct EFI_CONFIGURATION_TABLE EFI_CONFIGURATION_TABLE;
typedef struct EFI_LOADED_IMAGE_PROTOCOL EFI_LOADED_IMAGE_PROTOCOL;
typedef struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;
typedef struct EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;
typedef struct EFI_GRAPHICS_OUTPUT_PROTOCOL EFI_GRAPHICS_OUTPUT_PROTOCOL;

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

typedef struct {
    EFI_TABLE_HEADER Hdr;
    CHAR16* FirmwareVendor;
    UINT32 FirmwareRevision;
    EFI_HANDLE ConsoleInHandle;
    VOID* ConIn;
    EFI_HANDLE ConsoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* ConOut;
    EFI_HANDLE StandardErrorHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* StdErr;
    EFI_RUNTIME_SERVICES* RuntimeServices;
    EFI_BOOT_SERVICES* BootServices;
    UINTN NumberOfTableEntries;
    EFI_CONFIGURATION_TABLE* ConfigurationTable;
} EFI_SYSTEM_TABLE;

struct EFI_BOOT_SERVICES {
    EFI_TABLE_HEADER Hdr;
    VOID* RaiseTPL;
    VOID* RestoreTPL;
    EFI_STATUS (EFIAPI *AllocatePages)(int Type, int MemoryType, UINTN Pages, EFI_PHYSICAL_ADDRESS* Memory);
    EFI_STATUS (EFIAPI *FreePages)(EFI_PHYSICAL_ADDRESS Memory, UINTN Pages);
    EFI_STATUS (EFIAPI *GetMemoryMap)(UINTN* MemoryMapSize, VOID* MemoryMap, UINTN* MapKey, UINTN* DescriptorSize, UINT32* DescriptorVersion);
    VOID* AllocatePool;
    VOID* FreePool;
    VOID* CreateEvent;
    VOID* SetTimer;
    VOID* WaitForEvent;
    VOID* SignalEvent;
    VOID* CloseEvent;
    VOID* CheckEvent;
    VOID* InstallProtocolInterface;
    VOID* ReinstallProtocolInterface;
    VOID* UninstallProtocolInterface;
    EFI_STATUS (EFIAPI *HandleProtocol)(EFI_HANDLE Handle, EFI_GUID* Protocol, VOID** Interface);
    VOID* Reserved;
    VOID* RegisterProtocolNotify;
    VOID* LocateHandle;
    VOID* LocateDevicePath;
    VOID* InstallConfigurationTable;
    VOID* LoadImage;
    VOID* StartImage;
    VOID* Exit;
    VOID* UnloadImage;
    EFI_STATUS (EFIAPI *ExitBootServices)(EFI_HANDLE ImageHandle, UINTN MapKey);
    VOID* GetNextMonotonicCount;
    VOID* Stall;
    VOID* SetWatchdogTimer;
    VOID* ConnectController;
    VOID* DisconnectController;
    VOID* OpenProtocol;
    VOID* CloseProtocol;
    VOID* OpenProtocolInformation;
    VOID* ProtocolsPerHandle;
    VOID* LocateHandleBuffer;
    EFI_STATUS (EFIAPI *LocateProtocol)(EFI_GUID* Protocol, VOID* Registration, VOID** Interface);
};

struct EFI_LOADED_IMAGE_PROTOCOL {
    UINT32 Revision;
    EFI_HANDLE ParentHandle;
    EFI_SYSTEM_TABLE* SystemTable;
    EFI_HANDLE DeviceHandle;
    VOID* FilePath;
    VOID* Reserved;
    UINT32 LoadOptionsSize;
    VOID* LoadOptions;
    VOID* ImageBase;
    UINT64 ImageSize;
    int ImageCodeType;
    int ImageDataType;
    EFI_STATUS (EFIAPI *Unload)(EFI_HANDLE ImageHandle);
};

struct EFI_SIMPLE_FILE_SYSTEM_PROTOCOL {
    UINT64 Revision;
    EFI_STATUS (EFIAPI *OpenVolume)(EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* This, EFI_FILE_PROTOCOL** Root);
};

struct EFI_FILE_PROTOCOL {
    UINT64 Revision;
    EFI_STATUS (EFIAPI *Open)(EFI_FILE_PROTOCOL* This, EFI_FILE_PROTOCOL** NewHandle, CHAR16* FileName, UINT64 OpenMode, UINT64 Attributes);
    EFI_STATUS (EFIAPI *Close)(EFI_FILE_PROTOCOL* This);
    EFI_STATUS (EFIAPI *Delete)(EFI_FILE_PROTOCOL* This);
    EFI_STATUS (EFIAPI *Read)(EFI_FILE_PROTOCOL* This, UINTN* BufferSize, VOID* Buffer);
};

typedef struct {
    UINT32 Version;
    UINT32 HorizontalResolution;
    UINT32 VerticalResolution;
    UINT32 PixelFormat;
    UINT32 PixelInformation[4];
    UINT32 PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef struct {
    UINT32 MaxMode;
    UINT32 Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* Info;
    UINTN SizeOfInfo;
    EFI_PHYSICAL_ADDRESS FrameBufferBase;
    UINTN FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

struct EFI_GRAPHICS_OUTPUT_PROTOCOL {
    VOID* QueryMode;
    EFI_STATUS (EFIAPI *SetMode)(EFI_GRAPHICS_OUTPUT_PROTOCOL* This, UINT32 ModeNumber);
    VOID* Blt;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE* Mode;
};

typedef struct {
    VOID* framebuffer_base;
    UINT32 width;
    UINT32 height;
    UINT32 pixels_per_scanline;
    UINT32 pixel_format;
    VOID* memory_map;
    UINT64 memory_map_size;
    UINT64 memory_map_descriptor_size;
} BootInfo;

static EFI_GUID loaded_image_guid = {0x5B1B31A1,0x9562,0x11d2,{0x8E,0x3F,0x00,0xA0,0xC9,0x69,0x72,0x3B}};
static EFI_GUID fs_guid = {0x0964E5B22,0x6459,0x11D2,{0x8E,0x39,0x00,0xA0,0xC9,0x69,0x72,0x3B}};
static EFI_GUID gop_guid = {0x9042A9DE,0x23DC,0x4A38,{0x96,0xFB,0x7A,0xDE,0xD0,0x80,0x51,0x6A}};

static EFI_SYSTEM_TABLE* ST;
static unsigned char memory_map_buffer[65536];
static BootInfo boot_info;

static void print(CHAR16* text) {
    ST->ConOut->OutputString(ST->ConOut, text);
}

static void halt(CHAR16* message) {
    print(message);
    print(L"\r\n");
    while (1) {}
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable) {
    EFI_BOOT_SERVICES* BS;
    EFI_LOADED_IMAGE_PROTOCOL* loaded_image;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* fs;
    EFI_FILE_PROTOCOL* root;
    EFI_FILE_PROTOCOL* kernel_file;
    EFI_GRAPHICS_OUTPUT_PROTOCOL* gop;
    EFI_PHYSICAL_ADDRESS kernel_addr = 0x100000;
    UINTN kernel_size = 262144;
    UINTN map_size = sizeof(memory_map_buffer);
    UINTN map_key = 0;
    UINTN desc_size = 0;
    UINT32 desc_version = 0;
    EFI_STATUS status;
    void (*kernel_main)(BootInfo*);

    ST = SystemTable;
    BS = ST->BootServices;
    ST->ConOut->Reset(ST->ConOut, 0);
    ST->ConOut->ClearScreen(ST->ConOut);
    print(L"NusantaraOS UEFI Loader\r\n");

    status = BS->HandleProtocol(ImageHandle, &loaded_image_guid, (VOID**)&loaded_image);
    if (status != EFI_SUCCESS) halt(L"[ERROR] LoadedImage protocol gagal.");

    status = BS->HandleProtocol(loaded_image->DeviceHandle, &fs_guid, (VOID**)&fs);
    if (status != EFI_SUCCESS) halt(L"[ERROR] FileSystem protocol gagal.");

    status = fs->OpenVolume(fs, &root);
    if (status != EFI_SUCCESS) halt(L"[ERROR] Gagal membuka volume FAT32.");

    status = root->Open(root, &kernel_file, L"\\NUSANTARA\\KERNEL64.BIN", EFI_FILE_MODE_READ, 0);
    if (status != EFI_SUCCESS) halt(L"[ERROR] NUSANTARA\\KERNEL64.BIN tidak ditemukan.");

    status = BS->AllocatePages(AllocateAddress, EfiLoaderData, kernel_size / 4096, &kernel_addr);
    if (status != EFI_SUCCESS) halt(L"[ERROR] AllocatePages kernel gagal.");

    status = kernel_file->Read(kernel_file, &kernel_size, (VOID*)kernel_addr);
    kernel_file->Close(kernel_file);
    if (status != EFI_SUCCESS) halt(L"[ERROR] Gagal membaca kernel.");

    status = BS->LocateProtocol(&gop_guid, 0, (VOID**)&gop);
    if (status != EFI_SUCCESS) halt(L"[ERROR] GOP framebuffer tidak tersedia.");

    boot_info.framebuffer_base = (VOID*)gop->Mode->FrameBufferBase;
    boot_info.width = gop->Mode->Info->HorizontalResolution;
    boot_info.height = gop->Mode->Info->VerticalResolution;
    boot_info.pixels_per_scanline = gop->Mode->Info->PixelsPerScanLine;
    boot_info.pixel_format = gop->Mode->Info->PixelFormat;

    status = BS->GetMemoryMap(&map_size, memory_map_buffer, &map_key, &desc_size, &desc_version);
    if (status != EFI_SUCCESS) halt(L"[ERROR] GetMemoryMap gagal.");

    boot_info.memory_map = memory_map_buffer;
    boot_info.memory_map_size = map_size;
    boot_info.memory_map_descriptor_size = desc_size;

    print(L"Kernel loaded. ExitBootServices...\r\n");
    status = BS->ExitBootServices(ImageHandle, map_key);
    if (status != EFI_SUCCESS) {
        map_size = sizeof(memory_map_buffer);
        status = BS->GetMemoryMap(&map_size, memory_map_buffer, &map_key, &desc_size, &desc_version);
        if (status == EFI_SUCCESS) {
            boot_info.memory_map_size = map_size;
            boot_info.memory_map_descriptor_size = desc_size;
            status = BS->ExitBootServices(ImageHandle, map_key);
        }
    }
    if (status != EFI_SUCCESS) halt(L"[ERROR] ExitBootServices gagal.");

    kernel_main = (void (*)(BootInfo*))kernel_addr;
    kernel_main(&boot_info);
    return EFI_LOAD_ERROR;
}
