# Arsitektur NusantaraOS64

Dokumentasi detail arsitektur sistem NusantaraOS64.

## 📐 Overview Arsitektur

NusantaraOS64 menggunakan arsitektur berlapis (layered architecture) yang memisahkan concern antara bootloader, kernel core, driver, dan userspace.

```
┌─────────────────────────────────────┐
│     Userspace Applications          │
│  (Python Runtime, GUI, Utilities)   │
└─────────────────────────────────────┘
              ▲
              │ Syscall Interface (ABI x64)
              ▼
┌─────────────────────────────────────┐
│      Kernel64 Core (Ring-0)         │
├─────────────────────────────────────┤
│ - Process Manager & Task Scheduler  │
│ - Memory Manager (PMM, Paging, Heap)│
│ - Interrupt & Exception Handler     │
│ - Filesystem & Storage              │
│ - Device Drivers                    │
└─────────────────────────────────────┘
              ▲
              │ Bootloader
              ▼
┌─────────────────────────────────────┐
│      UEFI Bootloader (Ring-0)       │
│   (EFI/BOOT/BOOTX64.EFI)            │
└─────────────────────────────────────┘
              ▲
              │ Firmware
              ▼
┌─────────────────────────────────────┐
│      UEFI Firmware (Motherboard)    │
└─────────────────────────────────────┘
```

## 🔌 Boot Sequence

### Stage 1: UEFI Firmware
1. Motherboard UEFI firmware diaktifkan
2. Firmware melakukan POST (Power-On Self Test)
3. Firmware mencari boot device (USB, HDD)
4. Firmware membaca struktur UEFI FAT32 dari device

### Stage 2: UEFI Bootloader
**File**: `uefi/loaderx64.c` → Output: `EFI/BOOT/BOOTX64.EFI`

1. UEFI firmware mengeksekusi `BOOTX64.EFI`
2. Bootloader UEFI menjalankan:
   - Inisialisasi UEFI services dasar
   - Membaca UEFI memory map
   - Mencari dan memuat kernel image (`NUSANTARA/KERNEL64.BIN`)
   - Setup GDT dasar untuk transition ke long mode
   - Set UEFI graphics mode ke 1024x768 (optional)
   - Mengalihkan control ke kernel entry point

### Stage 3: Kernel Entry
**File**: `kernel64/kernel64.c:kernel_main()`

1. Long mode (64-bit) sudah aktif dari bootloader
2. Kernel melakukan inisialisasi:
   ```c
   kernel_main() {
     console_init();          // Framebuffer init
     serial_init();           // Serial COM1
     memory_init();           // PMM dari UEFI memory map
     gdt_init();              // Global Descriptor Table
     idt_init();              // Interrupt Descriptor Table
     paging_init();           // Paging setup
     keyboard_init();         // PS/2 keyboard
     shell_init();            // Kernel shell
   }
   ```

## 🧠 Memory Architecture

### Memory Layout

```
0x0000_0000_0000_0000 ┌──────────────────────┐
                      │   Userspace (Ring-3) │ ← Per-process virtual space
                      │                      │ (dalam rancana: per-process)
  USER_SPACE_END      ├──────────────────────┤
                      │    Kernel (Ring-0)   │
                      │  - Kernel code/data  │
                      │  - Kernel heap       │
                      │  - Kernel stacks     │
0xFFFF_8000_0000_0000 ├──────────────────────┤
                      │  Kernel Page Tables  │
                      │  & Direct mapping    │
0xFFFF_FFFF_FFFF_FFFF └──────────────────────┘
```

### Physical Memory Manager (PMM)

**File**: `kernel64/memory.c`

- Menggunakan **bitmap allocator**
- Bitmap diinisialisasi dari UEFI memory map
- Setiap bit mewakili 1 page (4KB)
- Functions:
  ```c
  void* pmm_alloc_page();              // Alokasi 1 halaman
  void* pmm_alloc_pages(size_t count); // Alokasi N halaman
  void pmm_free_page(void* addr);      // Dealokasi halaman
  void pmm_free_pages(void* addr, size_t count);
  ```

### Paging (Virtual Memory)

**File**: `kernel64/paging.c`

- 4-level page tables: PML4 → PDPT → PDT → PT
- Saat ini: **identity mapping** (virtual = physical)
- Page sizes supported:
  - 4KB pages (PT entry)
  - 2MB pages (PDT entry) - digunakan untuk kernel
  - 1GB pages (PDPT entry) - future optimization

- Setup paging:
  ```
  1. Alokasi PML4 (menggunakan PMM)
  2. Alokasi PDPT, PDT, PT sesuai kebutuhan
  3. Set permission bits:
     - Present, Write (R/W), User (U/S), eXecute Disable
  4. Load CR3 dengan PML4 physical address
  5. Enable paging (CR0.PG = 1)
  ```

### Heap Allocator

**File**: `kernel64/heap.c`

- Simple **first-fit allocator** untuk testing
- Menggunakan block linked-list
- Rencana: upgrade ke buddy allocator untuk production
- Functions:
  ```c
  void* malloc(size_t size);
  void free(void* ptr);
  void* realloc(void* ptr, size_t size);
  ```

## ⚡ Interrupt & Exception Handling

**File**: `kernel64/interrupts.c`

### Interrupt Descriptor Table (IDT)

- 256 entries untuk 256 interrupt/exception vectors
- Setup:
  ```
  Vector 0-31:   CPU Exceptions (Division by zero, Page fault, dll)
  Vector 32:     Timer (PIT IRQ0)
  Vector 33:     Keyboard (PS/2 IRQ1)
  Vector 48:     Syscall (via INT 0x30)
  Vector 255:    Reserved for future
  ```

### CPU Exceptions Ditangani

| Vector | Name | Handler |
|--------|------|---------|
| 0 | Division by Zero | Print error, halt |
| 1 | Debug | Debug breakpoint |
| 3 | Breakpoint | INT 3 breakpoint |
| 6 | Invalid Opcode | Dump regs, halt |
| 8 | Double Fault | Critical error |
| 11 | Segment Not Present | Ring check fail |
| 12 | Stack Segment Fault | Stack overflow |
| 13 | General Protection | Privilege violation |
| 14 | Page Fault | CR2 dump, stack trace |

### Interrupt Handlers

**Timer (IRQ0)**:
- Frequency: ~100 Hz (PIT interval)
- Handler: `timer_irq_handler()`
- Update: kernel tick counter, scheduler wake-up

**Keyboard (IRQ1)**:
- Handler: `keyboard_irq_handler()`
- Scan code → ASCII conversion
- Buffer input untuk shell

### System Calls

**File**: `kernel64/interrupts.c` (x64 syscall via INT 0x30)

- **ABI**: Microsoft x64 calling convention
  - RCX = arg0 (syscall number)
  - RDX = arg1
  - R8 = arg2
  - R9 = arg3
  - Return: RAX
  
- **Current Syscalls**:
  ```c
  #define SYS_WRITE   1  // write(fd, buf, len) → bytes written
  #define SYS_READ    2  // read(fd, buf, len) → bytes read
  #define SYS_EXIT    5  // exit(code) → no return
  #define SYS_OPEN    3  // open(path, flags) → fd
  #define SYS_CLOSE   4  // close(fd) → status
  ```

## 🎮 Task Management

**File**: `kernel64/apps.c`, syscall handlers

### Task Structure (Process Control Block)

```c
struct task {
  uint32_t pid;              // Process ID
  uint32_t state;            // TASK_READY, TASK_RUNNING, TASK_BLOCKED
  uint64_t rsp;              // Stack pointer saat task switch
  uint64_t entry_point;      // Entry address (user code)
  void* user_stack;          // User stack (ring-3)
  void* kernel_stack;        // Kernel stack (ring-0)
  uint64_t cr3;              // Page table (saat ini shared)
  // ... lebih banyak state untuk scheduler
};
```

### Task Creation

```c
void create_task(uint64_t entry) {
  // Alokasi PCB
  // Setup user stack
  // Setup kernel stack
  // Set initial register values
  // Insert ke ready queue
}
```

### Task Switching

**Minimal context switch** (akan ditingkatkan):

1. **Entry via syscall** (ring-3 → ring-0):
   - INT 0x30 trigger ke handler
   - Processor save RIP, RFLAGS, RSP otomatis
   
2. **Save user context**:
   ```asm
   mov qword [task->rsp], rax  // Save RAX, RBX, etc.
   ```

3. **Load kernel context**:
   ```asm
   mov rsp, kernel_stack  // Switch to kernel stack
   ```

4. **Handle syscall**:
   ```c
   syscall_handler() {
     switch(rax) {
       case SYS_WRITE: sys_write(); break;
       case SYS_EXIT: sys_exit(); break;
       ...
     }
   }
   ```

5. **Resume to user** (ring-0 → ring-3):
   - IRETQ instruction
   - Processor restore RIP, RFLAGS, RSP
   - Return ke user code

### Scheduler (Future)

- Timer-driven preemption setiap ~10ms
- Round-robin scheduling
- Priority queue untuk I/O blocking

## 🎹 Input/Output

### PS/2 Keyboard

**File**: `kernel64/keyboard.c`

- **Protocol**: PS/2 port 0x60 (data), 0x64 (command)
- **Interrupt-driven**: IRQ1 handler
- **Scan code table**:
  - Maintain US QWERTY keymap
  - Support shift, ctrl, alt modifiers (partial)
- **Input buffer**: Ring buffer (kernel shell input)

### Serial Console (COM1)

**File**: `kernel64/console.c`

- **Port**: 0x3F8 (COM1)
- **Baud rate**: 115200
- **Debug output**: semua kernel debug messages
- **Useful untuk**: Remote debugging via serial cable/VM

### Framebuffer Console

**File**: `kernel64/console.c`

- **Resolution**: 1024x768 (via VESA VBE dari UEFI)
- **Color**: 24-bit RGB (1 byte R, 1 byte G, 1 byte B)
- **Font**: Simple 8×16 bitmap font
- **Functions**:
  ```c
  void console_putchar(char c, int x, int y, uint32_t color);
  void console_print(const char *str, uint32_t color);
  void console_clear(uint32_t bg_color);
  ```

## 🔌 Drivers

### Storage (Future)

**Planned**:
- AHCI (SATA) - register enumeration, command submission
- NVMe (optional) - modern SSDs
- Basic partition table reading (MBR/GPT)

### Filesystem (Future)

**FAT32** (read-only untuk awal):
- Boot sector parsing
- FAT chain following
- File reading via syscall
- Directory listing

**ext4** (untuk future):
- Inode structure
- Block allocation
- Journaling (optional)

### USB (Future)

**xHCI (USB 3.0)**:
- PCI enumeration
- Device enumeration
- Endpoint management
- HID parsing (keyboard/mouse)

## 🎨 Userspace Interface

### Syscall Gateway

Userspace applications berkomunikasi dengan kernel melalui:

```c
// User mode (ring-3)
long write(int fd, const void *buf, unsigned long count) {
  return syscall(SYS_WRITE, fd, (uint64_t)buf, count);
}
```

Dimana `syscall` macro:
```asm
#define syscall(num, arg1, arg2, arg3) \
  ({ \
    long ret; \
    asm volatile("int $0x30" : "=a"(ret) : "c"(num), "d"(arg1), "r"(arg2), "r"(arg3)); \
    ret; \
  })
```

### Kernel Shell (Ring-0)

**File**: `kernel64/shell.c`

- Interactive command interpreter dalam kernel
- Commands:
  - `halo` - Print greeting
  - `sysinfo` - Memory, CPU info
  - `keytest` - Test keyboard
  - `typing` - Text input
  - `notes` - Notepad app
  - `bantuan` - Help menu
  - `reboot` - Reboot system
  - `halt` - Shutdown

### Test Applications (Ring-3)

**File**: `kernel64/apps.c`

- Simple "Hello from ring 3" test app
- Syscall testing (write, exit)
- Future: more complex user programs

## 🔧 Build System

**File**: `build-uefi.bat`, Makefile (dalam build/)

1. **Compile** kernel64 C code:
   ```bash
   x86_64-w64-mingw32-gcc -c kernel64/*.c -o build/obj/
   ```

2. **Assemble** startup code:
   ```bash
   nasm kernel64/startup.asm -f elf64 -o build/obj/startup.o
   ```

3. **Link** kernel binary:
   ```bash
   x86_64-w64-mingw32-ld -T linker.ld build/obj/*.o -o build/kernel64.elf
   ```

4. **Extract** pure binary:
   ```bash
   x86_64-w64-mingw32-objcopy -O binary kernel64.elf KERNEL64.BIN
   ```

5. **Compile** UEFI bootloader:
   ```bash
   x86_64-w64-mingw32-gcc -c uefi/loaderx64.c -o build/obj/bootloader.o
   x86_64-w64-mingw32-ld ... -o BOOTX64.EFI
   ```

6. **Create** FAT32 disk image:
   ```bash
   qemu-img create disk.img 256M
   # Format & copy files
   ```

## 📊 Data Flow Examples

### Example 1: User Program Writes Text

```
[User Ring-3 App]
     |
     v
  write(1, "Hello", 5)
     |
     v syscall(SYS_WRITE, fd, buf, len)
     |
     v INT 0x30 interrupt
     |
[Kernel Ring-0]
     |
     v syscall_handler() → sys_write()
     |
     v console_print() or framebuffer_write()
     |
     v Display text on screen
     |
     v Return to user via IRETQ
     |
[User Ring-3 App continues]
```

### Example 2: Keyboard Input

```
[User presses 'A' key]
     |
     v Keyboard controller detects (PS/2)
     |
     v Interrupt signal (IRQ1)
     |
     v CPU jumps to IDT entry 33
     |
[Kernel Ring-0]
     |
     v keyboard_irq_handler()
     |
     v Read scan code from port 0x60
     |
     v Convert to ASCII ('A')
     |
     v Add to input buffer
     |
     v Send EOI to PIC
     |
     v IRETQ to interrupted context
     |
[Shell/App gets character from buffer]
```

### Example 3: Page Fault

```
[User App accesses invalid memory]
     |
     v CPU detects page not present
     |
     v Interrupt signal (Exception vector 14)
     |
     v CPU jumps to IDT entry 14
     |
[Kernel Ring-0]
     |
     v page_fault_handler()
     |
     v Read CR2 (faulting address)
     |
     v Determine cause:
        - Not present → allocate page
        - Protection violation → generate signal
     |
     v Either handle or kill process
     |
     v IRETQ to retry or exit
```

## 🎯 Design Principles

1. **Simplicity First**: Implementasi minimal yang berfungsi lebih baik dari kompleks yang buggy
2. **Layering**: Separation of concerns antara layers
3. **KISS (Keep It Simple, Stupid)**: Avoid over-engineering
4. **UEFI Compliance**: Leverage UEFI standard features
5. **x64 Standard ABI**: Use Microsoft x64 convention untuk compatibility
6. **Testable**: Setiap komponen punya test/verification path

## 🔮 Future Architecture Improvements

1. **Per-process Virtual Memory**: Setiap process punya page table sendiri
2. **Multi-core SMP**: Support multiple CPU cores
3. **Preemptive Scheduling**: Timer-driven task switching
4. **Memory Protection**: Separate kernel/user memory completely
5. **Device Tree/ACPI**: Dynamic hardware discovery
6. **Modular Drivers**: Loadable kernel modules
7. **Virtual Devices**: Device abstraction layer

---

**Last Updated**: Juni 2026  
**Architecture Version**: 1.0
