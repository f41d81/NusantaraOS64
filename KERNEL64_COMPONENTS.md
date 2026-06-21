# Kernel64 Components Documentation

Dokumentasi detail tentang setiap komponen dalam kernel64 NusantaraOS.

## 📋 Daftar Isi

- [Console Output](#console-output)
- [Memory Management](#memory-management)
- [Paging & Virtual Memory](#paging--virtual-memory)
- [GDT & Segment Management](#gdt--segment-management)
- [Interrupts & Exceptions](#interrupts--exceptions)
- [Keyboard Input](#keyboard-input)
- [Task Management](#task-management)
- [Heap Allocator](#heap-allocator)
- [System Calls](#system-calls)
- [Kernel Shell](#kernel-shell)

---

## 🖥️ Console Output

**Files**: `kernel64/console.c`, `kernel64/console.h`

### Overview

Console component menangani semua output ke user, termasuk:
- Framebuffer output (video memory)
- VGA text mode (fallback)
- Serial debug output (COM1)

### Framebuffer Output

#### Data Structures

```c
struct Framebuffer {
    uint32_t *base;        // Virtual address dari framebuffer
    uint32_t width;        // 1024
    uint32_t height;       // 768
    uint32_t stride;       // Bytes per scanline
    uint32_t bpp;          // Bits per pixel (24 or 32)
};

// Global framebuffer
static struct Framebuffer fb;
```

#### Resolution & Color

- **Resolution**: 1024 × 768 pixels (VESA VBE standard)
- **Color Mode**: 24-bit RGB (8-bit R, 8-bit G, 8-bit B)
- **Per-pixel**: 4 bytes (RGB + padding byte)

#### Functions

```c
/**
 * Initialize framebuffer dari UEFI GOP (Graphics Output Protocol)
 * Called dari kernel_main() dengan base address dari bootloader
 */
void console_init(uint64_t fb_base, uint32_t width, uint32_t height);

/**
 * Putchar - tulis satu karakter ke framebuffer
 * Menggunakan 8×16 bitmap font
 */
void console_putchar(char c, int x, int y, uint32_t color);

/**
 * Print string ke framebuffer dengan wrapping
 */
void console_print(const char *str, uint32_t color);

/**
 * Clear screen dengan background color
 */
void console_clear(uint32_t bg_color);

/**
 * Newline - move cursor ke line berikutnya
 */
void console_newline(void);

/**
 * Print hex value (debugging)
 */
void console_print_hex(uint64_t value);
```

### Font Rendering

```c
// Built-in 8×16 bitmap font (US ASCII)
static const uint8_t font_8x16[256][16] = {
    // Setiap karakter = 8 pixels wide × 16 pixels tall
    // Represented as 16 bytes (1 byte per row)
    [0x41] = {  // 'A'
        0x18, 0x3C, 0x3C, 0x66, 0x66, 0x7E, 0x66, 0x66,
        0x66, 0x66, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    },
    // ...
};

// Render karakter dengan font
void font_render(char c, uint32_t *fb, int x, int y, uint32_t color) {
    const uint8_t *glyph = font_8x16[c];
    for (int row = 0; row < 16; row++) {
        uint8_t byte = glyph[row];
        for (int col = 0; col < 8; col++) {
            if (byte & (1 << (7 - col))) {
                // Set pixel
                fb[(y + row) * width + (x + col)] = color;
            }
        }
    }
}
```

### Serial Debug Output

```c
/**
 * Inisialisasi COM1 (serial port)
 * Baud rate: 115200, 8N1 (8 data bits, no parity, 1 stop bit)
 */
void serial_init(void);

/**
 * Write single byte ke serial port
 */
void serial_write_byte(uint8_t byte);

/**
 * Write string ke serial port
 */
void serial_write(const char *str);

/**
 * Print dengan format (printf-like)
 */
void debug_printf(const char *fmt, ...);
```

#### Serial Port I/O

```c
// Standard COM1 port addresses
#define COM1_DATA       0x3F8      // Data register
#define COM1_STATUS     0x3F9      // Status register  
#define COM1_CONTROL    0x3FA      // Control register
#define COM1_LINE_CTL   0x3FB      // Line control
#define COM1_MODEM_CTL  0x3FC      // Modem control
#define COM1_LINE_STS   0x3FD      // Line status

// Initialization sequence
void serial_init() {
    // Disable interrupts
    outb(COM1_STATUS, 0x00);
    
    // Set baud rate to 115200
    // Divisor = 115200 / baud_rate (here: 1)
    outb(COM1_LINE_CTL, 0x80);      // Enable divisor access
    outb(COM1_DATA, 0x01);           // Divisor low byte
    outb(COM1_STATUS, 0x00);         // Divisor high byte
    
    // 8 bits, no parity, 1 stop bit
    outb(COM1_LINE_CTL, 0x03);
    
    // Enable FIFO
    outb(COM1_CONTROL, 0xC7);
    
    // Set DTR, RTS, OUT2
    outb(COM1_MODEM_CTL, 0x0B);
}
```

### Color Definitions

```c
// Standard VGA colors (RGB)
#define COLOR_BLACK         0x000000
#define COLOR_BLUE          0x0000FF
#define COLOR_GREEN         0x00FF00
#define COLOR_CYAN          0x00FFFF
#define COLOR_RED           0xFF0000
#define COLOR_MAGENTA       0xFF00FF
#define COLOR_YELLOW        0xFFFF00
#define COLOR_WHITE         0xFFFFFF

// Kernel themed colors
#define COLOR_NUSANTARA     0xFF6600  // Orange
#define COLOR_TEXT          0xFFFFFF  // White
#define COLOR_ERROR         0xFF0000  // Red
#define COLOR_SUCCESS       0x00FF00  // Green
```

---

## 🧠 Memory Management

**Files**: `kernel64/memory.c`, `kernel64/memory.h`

### Physical Memory Manager (PMM)

#### Bitmap Allocator

```c
// Global PMM state
static struct {
    void *bitmap;              // Bitmap array
    uint64_t total_pages;      // Total number of pages
    uint64_t free_pages;       // Free page count
    uint64_t used_pages;       // Used page count
} pmm_state;

#define PAGES_PER_BYTE      8   // 8 bits = 8 pages
```

#### Allocation Algorithm

```c
/**
 * Alokasi satu halaman (4KB) dari PMM
 * 
 * Algorithm:
 * 1. Cari byte dalam bitmap yang bukan 0xFF
 * 2. Dalam byte, cari bit yang 0 (tidak dialokasi)
 * 3. Set bit menjadi 1
 * 4. Return alamat fisik yang sesuai
 * 
 * Time complexity: O(n) dimana n = total pages
 * (Will optimize ke bitmap tree untuk production)
 */
void *pmm_alloc_page(void) {
    for (uint64_t byte_idx = 0; byte_idx < bitmap_size; byte_idx++) {
        uint8_t byte = pmm_state.bitmap[byte_idx];
        
        // Skip fully allocated bytes
        if (byte == 0xFF) continue;
        
        // Find first unallocated bit
        for (int bit = 0; bit < 8; bit++) {
            if (!(byte & (1 << bit))) {
                // Mark as allocated
                pmm_state.bitmap[byte_idx] |= (1 << bit);
                
                // Calculate physical address
                uint64_t page_idx = byte_idx * 8 + bit;
                void *phys_addr = (void *)(page_idx * PAGE_SIZE);
                
                pmm_state.free_pages--;
                pmm_state.used_pages++;
                
                return phys_addr;
            }
        }
    }
    
    // Out of memory
    return NULL;
}

/**
 * Free satu halaman yang sudah dialokasi
 */
void pmm_free_page(void *addr) {
    uint64_t page_idx = (uint64_t)addr / PAGE_SIZE;
    uint64_t byte_idx = page_idx / 8;
    uint8_t bit = page_idx % 8;
    
    // Clear the bit
    pmm_state.bitmap[byte_idx] &= ~(1 << bit);
    
    pmm_state.free_pages++;
    pmm_state.used_pages--;
}
```

#### Initialization dari UEFI Memory Map

```c
/**
 * Inisialisasi PMM dari UEFI memory map
 * UEFI bootloader memberikan memory map pada startup
 */
void pmm_init(void *memory_map, uint32_t memory_map_size) {
    // Parse UEFI_MEMORY_DESCRIPTOR entries
    // Mark konventional memory sebagai free
    // Mark reserved/loader code sebagai used
    
    // Setup bitmap
    // Total memory dibagi 4KB = total_pages
    // Bitmap size = total_pages / 8 bytes
}
```

#### Statistics

```c
/**
 * Get memory statistics
 */
struct MemoryStats {
    uint64_t total_pages;
    uint64_t free_pages;
    uint64_t used_pages;
    uint64_t total_bytes;
    uint64_t free_bytes;
};

struct MemoryStats pmm_get_stats(void) {
    return (struct MemoryStats) {
        .total_pages = pmm_state.total_pages,
        .free_pages = pmm_state.free_pages,
        .used_pages = pmm_state.used_pages,
        .total_bytes = pmm_state.total_pages * PAGE_SIZE,
        .free_bytes = pmm_state.free_pages * PAGE_SIZE
    };
}
```

---

## 📄 Paging & Virtual Memory

**Files**: `kernel64/paging.c`, `kernel64/paging.h`

### 4-Level Page Tables

```c
// Page table structure (64-bit entries)
typedef uint64_t PageTableEntry;

// Page table flags (in entry bits)
#define PTE_PRESENT     0x001   // Page present in memory
#define PTE_WRITE       0x002   // Writable (R/W)
#define PTE_USER        0x004   // User accessible (U/S)
#define PTE_WRITETHROUGH 0x008  // Write-through caching
#define PTE_NOCACHE     0x010   // Disable caching
#define PTE_ACCESSED    0x020   // Accessed
#define PTE_DIRTY       0x040   // Dirty (written)
#define PTE_LARGE       0x080   // Large page (2MB/1GB)
#define PTE_NX          0x8000000000000000  // No execute

// 4-level page table hierarchy
typedef struct {
    PageTableEntry *pml4;       // Page Map Level 4 (top)
    PageTableEntry *pdpt;       // Page Directory Pointer Tables
    PageTableEntry *pdt;        // Page Directory Tables
    PageTableEntry *pt;         // Page Tables
} PageTableSet;
```

### Address Translation

```
Virtual Address (48-bit significant):
┌──────────┬──────────┬──────────┬──────────┬───────────────┐
│PML4 index│PDPT index│ PDT index│ PT index │ Page offset   │
│  9 bits  │  9 bits  │  9 bits  │  9 bits  │   12 bits     │
│ [47..39] │ [38..30] │ [29..21] │ [20..12] │  [11..0]      │
└──────────┴──────────┴──────────┴──────────┴───────────────┘

Translation:
1. Read CR3 → Get PML4 address
2. PML4[VAddr[47..39]] → PDPT address
3. PDPT[VAddr[38..30]] → PDT address
4. PDT[VAddr[29..21]] → PT address
5. PT[VAddr[20..12]] → Page address
6. Page address + VAddr[11..0] → Physical address
```

### Paging Initialization

```c
/**
 * Initialize paging system (identity mapping)
 * 
 * Currently: Virtual address = Physical address
 * (Akan berubah ke per-process virtual space di future)
 */
void paging_init(void) {
    // 1. Allocate PML4 (menggunakan PMM)
    uint64_t *pml4 = pmm_alloc_page();
    memset(pml4, 0, PAGE_SIZE);
    
    // 2. Setup identity mapping untuk kernel
    //    Map physical 0x0 - 0x80000000 to virtual 0xFFFF800000000000
    for (uint64_t phys = 0; phys < 0x80000000; phys += 2*MB) {
        // Create PDPT entry (2MB large page)
        create_large_page_mapping(pml4, phys, phys, PTE_WRITE);
    }
    
    // 3. Load CR3 dengan PML4 address
    asm volatile("mov %%rax, %%cr3" : : "a"((uint64_t)pml4));
    
    // 4. Enable paging (set CR0.PG)
    uint64_t cr0;
    asm volatile("mov %%cr0, %%rax" : "=a"(cr0));
    cr0 |= 0x80000000;  // Enable PG bit
    asm volatile("mov %%rax, %%cr0" : : "a"(cr0));
}
```

### Page Fault Handler

```c
/**
 * Page fault exception handler (Vector 14)
 * 
 * Pada page fault, CPU:
 * - Saves error code di stack
 * - Sets CR2 ke faulting address
 * - Jumps ke handler
 */
void page_fault_handler(uint64_t error_code) {
    uint64_t cr2;
    asm volatile("mov %%cr2, %%rax" : "=a"(cr2));
    
    printf("[PAGE FAULT] At 0x%016lx, error code: 0x%x\n", cr2, error_code);
    
    // Parse error code
    if (error_code & 0x1) {
        printf("  - Page protection violation\n");
    } else {
        printf("  - Page not present\n");
    }
    
    if (error_code & 0x2) {
        printf("  - Write violation\n");
    } else {
        printf("  - Read violation\n");
    }
    
    if (error_code & 0x4) {
        printf("  - User mode access\n");
    }
    
    // For now: halt
    // Future: handle by allocating page, fixing permission, etc.
    asm volatile("hlt");
}
```

---

## 🔐 GDT & Segment Management

**Files**: `kernel64/gdt.c`, `kernel64/gdt.h`

### Global Descriptor Table

```c
// GDT Entry (64-bit, 8 bytes)
typedef struct {
    uint16_t limit_low;         // Bits 0-15 of limit
    uint16_t base_low;          // Bits 0-15 of base
    uint8_t base_mid;           // Bits 16-23 of base
    uint8_t access;             // Access flags
    uint8_t limit_high : 4;     // Bits 16-19 of limit
    uint8_t flags : 4;          // Flags
    uint8_t base_high;          // Bits 24-31 of base
} __attribute__((packed)) GDTEntry;

// System Segment Descriptor (16 bytes, for TSS)
typedef struct {
    uint16_t limit_low;
    uint16_t base_low;
    uint8_t base_mid;
    uint8_t type;               // TSS type
    uint8_t limit_high;
    uint8_t base_vhigh;
    uint32_t base_upper;        // Bits 32-63 of base (for 64-bit)
    uint32_t reserved;
} __attribute__((packed)) SystemGDTEntry;

// Access byte bits
#define SEG_PRESENT     0x80    // Segment present
#define SEG_PRIV_3      0x60    // Ring 3 (user)
#define SEG_PRIV_0      0x00    // Ring 0 (kernel)
#define SEG_CODE        0x08    // Code segment
#define SEG_DATA        0x00    // Data segment
#define SEG_CONFORM     0x04    // Conforming (code only)
#define SEG_READ        0x02    // Readable (code) / Writable (data)
#define SEG_ACCESSED    0x01    // Accessed

// Flags byte bits
#define FLAG_LONG_MODE  0x20    // Long mode (64-bit)
#define FLAG_SIZE       0x40    // 32-bit
#define FLAG_GRANUL     0x80    // 4KB granularity
```

### GDT Setup

```c
// Global GDT
static GDTEntry gdt[10];  // 10 descriptors

// Global descriptor table pointer
static struct {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed)) gdtr;

#define KERNEL_CS  0x08    // Code segment selector
#define KERNEL_DS  0x10    // Data segment selector
#define USER_CS    0x18    // User code selector
#define USER_DS    0x20    // User data selector
#define TSS_SELECTOR 0x28  // TSS selector

void gdt_init(void) {
    // Null descriptor (required)
    gdt[0] = (GDTEntry){0};
    
    // Kernel code segment (ring 0)
    gdt[1] = (GDTEntry){
        .limit_low = 0xFFFF,
        .base_low = 0,
        .base_mid = 0,
        .access = SEG_PRESENT | SEG_CODE | SEG_READ,
        .limit_high = 0xF,
        .flags = FLAG_LONG_MODE | FLAG_GRANUL
    };
    
    // Kernel data segment (ring 0)
    gdt[2] = (GDTEntry){
        .limit_low = 0xFFFF,
        .base_low = 0,
        .base_mid = 0,
        .access = SEG_PRESENT | SEG_DATA | SEG_READ,
        .limit_high = 0xF,
        .flags = FLAG_LONG_MODE | FLAG_GRANUL
    };
    
    // User code segment (ring 3)
    gdt[3] = (GDTEntry){
        .limit_low = 0xFFFF,
        .base_low = 0,
        .base_mid = 0,
        .access = SEG_PRESENT | SEG_PRIV_3 | SEG_CODE | SEG_READ,
        .limit_high = 0xF,
        .flags = FLAG_LONG_MODE | FLAG_GRANUL
    };
    
    // ... TSS descriptor ...
    
    // Load GDT
    gdtr.limit = sizeof(gdt) - 1;
    gdtr.base = (uint64_t)gdt;
    
    asm volatile("lgdt %0" : : "m"(gdtr));
    
    // Reload segment registers
    asm volatile(
        "pushq %0;"
        "leaq 1f(%%rip), %%rax;"
        "pushq %%rax;"
        "lretq;"
        "1:"
        : : "i"(KERNEL_CS)
        : "rax"
    );
}
```

### Task State Segment (TSS)

```c
typedef struct {
    uint32_t reserved;
    uint64_t rsp0;              // Kernel RSP (for ring transitions)
    uint64_t rsp1;
    uint64_t rsp2;
    uint64_t reserved_1;
    uint64_t ist1;              // Interrupt Stack Table
    uint64_t ist2;
    uint64_t ist3;
    uint64_t ist4;
    uint64_t ist5;
    uint64_t ist6;
    uint64_t ist7;
    uint64_t reserved_2;
    uint16_t reserved_3;
    uint16_t iopb;              // I/O permission bitmap
} __attribute__((packed)) TSS;

// Global TSS
static TSS tss;

void tss_init(void) {
    // Kernel stack untuk ring 3 → ring 0 transitions
    tss.rsp0 = (uint64_t)kernel_stack + KERNEL_STACK_SIZE;
    
    // Load TSS
    asm volatile("ltr %0" : : "r"((uint16_t)TSS_SELECTOR));
}
```

---

## ⚡ Interrupts & Exceptions

**Files**: `kernel64/interrupts.c`, `kernel64/interrupts.h`

### Interrupt Descriptor Table (IDT)

```c
// IDT Entry (16 bytes)
typedef struct {
    uint16_t offset_low;        // Bits 0-15 of handler address
    uint16_t selector;          // GDT selector
    uint8_t ist;                // IST (Interrupt Stack Table) index
    uint8_t type_attr;          // Type and attributes
    uint16_t offset_mid;        // Bits 16-31 of handler address
    uint32_t offset_high;       // Bits 32-63 of handler address
    uint32_t reserved;
} __attribute__((packed)) IDTEntry;

// Type attributes
#define IDT_TYPE_INTERRUPT  0x0E  // Interrupt gate
#define IDT_TYPE_TRAP       0x0F  // Trap gate
#define IDT_PRESENT         0x80  // Entry present

static IDTEntry idt[256];  // 256 interrupt vectors

void idt_init(void) {
    // Setup exception handlers (0-31)
    for (int i = 0; i < 32; i++) {
        set_idt_entry(i, (uint64_t)exception_handlers[i], 
                      IDT_TYPE_INTERRUPT | IDT_PRESENT);
    }
    
    // Setup IRQ handlers (32-47)
    for (int i = 0; i < 16; i++) {
        set_idt_entry(32 + i, (uint64_t)irq_handlers[i],
                      IDT_TYPE_INTERRUPT | IDT_PRESENT);
    }
    
    // Setup syscall vector (48)
    set_idt_entry(0x30, (uint64_t)syscall_handler,
                  IDT_TYPE_TRAP | IDT_PRESENT);
    
    // Load IDT
    struct {
        uint16_t limit;
        uint64_t base;
    } __attribute__((packed)) idtr = {
        .limit = sizeof(idt) - 1,
        .base = (uint64_t)idt
    };
    
    asm volatile("lidt %0" : : "m"(idtr));
}
```

### Exception Handlers

```asm
; Assembly exception handler stub (dalam kernel64/exceptions.asm)

; Exception vector 0: Division by Zero
extern exception_0_handler
global exception_0_stub
exception_0_stub:
    pushq $0            ; No error code
    pushq $0            ; Vector number (0)
    jmp common_exception

; Exception vector 14: Page Fault (has error code)
extern exception_14_handler  
global exception_14_stub
exception_14_stub:
    ; Error code already pushed by CPU
    pushq $14           ; Vector number
    jmp common_exception

common_exception:
    ; Save registers
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    
    ; Call C handler
    pop %rdi            ; vector number
    call exception_handler
    
    ; Restore registers & iret
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax
    add $16, %rsp       ; Skip vector and error code
    iretq
```

### Exception Dispatcher

```c
void exception_handler(int vector, uint64_t error_code, uint64_t rip) {
    printf("[EXCEPTION] Vector %d at 0x%lx, error: 0x%lx\n", 
           vector, rip, error_code);
    
    switch (vector) {
        case 0:  // Division by zero
            printf("Division by zero!\n");
            break;
            
        case 6:  // Invalid opcode
            printf("Invalid opcode!\n");
            break;
            
        case 13: // General protection
            printf("General protection fault!\n");
            break;
            
        case 14: // Page fault
            page_fault_handler(error_code);
            break;
            
        default:
            printf("Unhandled exception %d\n", vector);
    }
    
    // Halt
    asm volatile("hlt");
}
```

---

## 🎹 Keyboard Input

**Files**: `kernel64/keyboard.c`, `kernel64/keyboard.h`

### PS/2 Keyboard Protocol

```c
// PS/2 controller ports
#define PS2_CTRL_DATA       0x60    // Data port
#define PS2_CTRL_STATUS     0x64    // Status register
#define PS2_CTRL_CMD        0x64    // Command port

// Scan code tables
static const char scancode_table[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8',
    '9', '0', '-', '=', '\b', '\t',
    'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p',
    '[', ']', '\n', 0,  // Control key
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';',
    '\'', '`', 0,
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.',
    '/', 0,  // Shift
    '*', 0, ' ', 0,     // Alt, spacebar
    // ... F1-F10 keys, etc.
};

// Keyboard state
struct {
    uint8_t buffer[256];    // Input buffer
    int head, tail;         // Ring buffer pointers
    bool shift, ctrl, alt;
    bool caps_lock;
} keyboard_state;
```

### Keyboard Interrupt Handler

```c
/**
 * IRQ1 handler - PS/2 keyboard interrupt
 * Called setiap kali tombol ditekan/dilepas
 */
void keyboard_irq_handler(void) {
    // Read scan code dari port 0x60
    uint8_t scan_code = inb(PS2_CTRL_DATA);
    
    // Check if break code (key released)
    if (scan_code & 0x80) {
        // Key released
        int key_code = scan_code & 0x7F;
        
        if (key_code == 0x36) shift = false;  // Right shift
        if (key_code == 0x2A) shift = false;  // Left shift
        if (key_code == 0x38) alt = false;    // Alt
        if (key_code == 0x1D) ctrl = false;   // Ctrl
        
        return;
    }
    
    // Key pressed
    int key_code = scan_code;
    
    // Handle special keys
    if (key_code == 0x2A || key_code == 0x36) {
        shift = true;
        return;
    }
    
    if (key_code == 0x38) {
        alt = true;
        return;
    }
    
    if (key_code == 0x1D) {
        ctrl = true;
        return;
    }
    
    if (key_code == 0x3A) {
        caps_lock = !caps_lock;  // Toggle caps lock
        return;
    }
    
    // Get ASCII character
    char c = scancode_table[key_code];
    
    if (c > 0) {
        // Apply shift
        if (shift && c >= 'a' && c <= 'z') {
            c = c - 'a' + 'A';
        }
        
        // Add ke buffer
        keyboard_buffer_push(c);
    }
    
    // Send EOI (End of Interrupt) to PIC
    pic_send_eoi(1);  // IRQ1
}
```

### Input Buffer Management

```c
/**
 * Ring buffer untuk keyboard input
 */
void keyboard_buffer_push(char c) {
    if (((keyboard_state.tail + 1) % 256) == keyboard_state.head) {
        // Buffer full, ignore
        return;
    }
    
    keyboard_state.buffer[keyboard_state.tail] = c;
    keyboard_state.tail = (keyboard_state.tail + 1) % 256;
}

char keyboard_buffer_pop(void) {
    if (keyboard_state.head == keyboard_state.tail) {
        return '\0';  // Buffer empty
    }
    
    char c = keyboard_state.buffer[keyboard_state.head];
    keyboard_state.head = (keyboard_state.head + 1) % 256;
    return c;
}
```

---

## 🎯 Task Management

**Files**: `kernel64/apps.c`, `kernel64/apps.h`

### Task Control Block

```c
// Task states
#define TASK_FREE       0
#define TASK_READY      1
#define TASK_RUNNING    2
#define TASK_BLOCKED    3

// Task structure
struct Task {
    uint32_t pid;              // Process ID
    uint32_t state;            // Current state
    
    // Registers saved on context switch
    uint64_t rsp;              // Stack pointer
    uint64_t rax, rbx, rcx, rdx;
    uint64_t rsi, rdi;
    uint64_t rbp, r8, r9, r10, r11, r12, r13, r14, r15;
    
    // Memory
    void *user_stack;          // User space stack
    void *kernel_stack;        // Kernel space stack
    uint64_t cr3;              // Page table (PDPT)
    
    // Entry point
    uint64_t entry_point;
    
    // Scheduling
    uint64_t cpu_time;         // CPU time in ticks
    uint32_t priority;         // Priority (0-255)
};

// Task table
#define MAX_TASKS 64
static struct Task task_table[MAX_TASKS];
static uint32_t current_task_id = 0;
```

### Task Creation

```c
uint32_t task_create(uint64_t entry_point) {
    // Find free task slot
    uint32_t pid = 0;
    for (pid = 0; pid < MAX_TASKS; pid++) {
        if (task_table[pid].state == TASK_FREE) {
            break;
        }
    }
    
    if (pid >= MAX_TASKS) {
        return -1;  // No free slots
    }
    
    // Allocate stacks
    struct Task *task = &task_table[pid];
    task->user_stack = pmm_alloc_page();
    task->kernel_stack = pmm_alloc_page();
    
    // Setup stack (reversed order untuk IRETQ)
    uint64_t *kstack = (uint64_t *)((uint64_t)task->kernel_stack + 4096);
    
    // Push return address (will IRETQ to user mode)
    *--kstack = USER_DS;        // SS
    *--kstack = (uint64_t)task->user_stack + 4096;  // RSP
    *--kstack = 0x200;          // RFLAGS (interrupt enabled)
    *--kstack = USER_CS;        // CS
    *--kstack = entry_point;    // RIP
    *--kstack = 0;              // Error code (dummy)
    
    task->rsp = (uint64_t)kstack;
    task->entry_point = entry_point;
    task->pid = pid;
    task->state = TASK_READY;
    task->cr3 = (uint64_t)pml4;  // Share kernel page table
    task->priority = 128;
    
    return pid;
}
```

### Task Switching

```asm
; Switch to next task
; Input: RDI = pointer to next task structure

global task_switch
task_switch:
    ; Save current task registers
    push rbx
    push r12
    push r13
    push r14
    push r15
    
    ; Save RSP
    mov [rsi + TASK_RSP_OFFSET], rsp
    
    ; Switch to new task RSP
    mov rsp, [rdi + TASK_RSP_OFFSET]
    
    ; Load new task registers
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    
    ret
```

---

## 🧳 Heap Allocator

**Files**: `kernel64/heap.c`, `kernel64/heap.h`

### Block-based Allocator

```c
// Memory block header
struct HeapBlock {
    size_t size;                // Block size (including header)
    bool in_use;                // Allocated or free
    struct HeapBlock *next;     // Next block
};

// Heap state
static struct {
    struct HeapBlock *blocks;   // Linked list of blocks
    void *start;                // Heap start address
    void *end;                  // Heap end address
    size_t total_size;
} heap_state;

void heap_init(void *start, size_t size) {
    heap_state.start = start;
    heap_state.end = (void *)((uint64_t)start + size);
    heap_state.total_size = size;
    
    // Create first block (entire heap free)
    struct HeapBlock *block = (struct HeapBlock *)start;
    block->size = size;
    block->in_use = false;
    block->next = NULL;
    
    heap_state.blocks = block;
}

/**
 * First-fit allocation algorithm
 */
void *malloc(size_t size) {
    size += sizeof(struct HeapBlock);  // Include header
    
    struct HeapBlock *block = heap_state.blocks;
    
    while (block) {
        if (!block->in_use && block->size >= size) {
            // Found suitable block
            block->in_use = true;
            
            // Split block if there's excess space
            if (block->size > size) {
                struct HeapBlock *new_block = 
                    (struct HeapBlock *)((uint64_t)block + size);
                new_block->size = block->size - size;
                new_block->in_use = false;
                new_block->next = block->next;
                
                block->size = size;
                block->next = new_block;
            }
            
            return (void *)((uint64_t)block + sizeof(struct HeapBlock));
        }
        
        block = block->next;
    }
    
    return NULL;  // Out of memory
}

void free(void *ptr) {
    if (!ptr) return;
    
    struct HeapBlock *block = 
        (struct HeapBlock *)((uint64_t)ptr - sizeof(struct HeapBlock));
    
    block->in_use = false;
    
    // TODO: Implement block coalescing to reduce fragmentation
}
```

---

## 🔗 System Calls

**Files**: `kernel64/interrupts.c` (syscall handler section)

### Syscall ABI

```c
// Microsoft x64 calling convention for syscalls
// INT 0x30 vector

// Register mapping:
//   RCX = syscall number
//   RDX = arg1 (fd for write)
//   R8  = arg2 (buffer pointer)
//   R9  = arg3 (count)
// Return: RAX = result

#define SYS_READ    1
#define SYS_WRITE   2
#define SYS_OPEN    3
#define SYS_CLOSE   4
#define SYS_EXIT    5

// Userspace wrapper
long syscall(long num, long arg1, long arg2, long arg3) {
    long ret;
    asm volatile(
        "int $0x30"
        : "=a"(ret)
        : "c"(num), "d"(arg1), "r"(arg2), "r"(arg3)
        : "memory"
    );
    return ret;
}

// Usage
ssize_t write(int fd, const void *buf, size_t count) {
    return syscall(SYS_WRITE, fd, (long)buf, count);
}
```

### Syscall Dispatcher

```c
/**
 * Main syscall handler - INT 0x30
 */
long syscall_handler(long num, long arg1, long arg2, long arg3) {
    switch (num) {
        case SYS_READ:
            return sys_read(arg1, (void *)arg2, arg3);
            
        case SYS_WRITE:
            return sys_write(arg1, (void *)arg2, arg3);
            
        case SYS_OPEN:
            return sys_open((const char *)arg1, arg2);
            
        case SYS_CLOSE:
            return sys_close(arg1);
            
        case SYS_EXIT:
            sys_exit(arg1);
            return 0;  // Never reached
            
        default:
            return -1;  // Unknown syscall
    }
}

long sys_write(int fd, const void *buf, size_t count) {
    if (fd == 1) {  // stdout
        for (size_t i = 0; i < count; i++) {
            console_putchar(((const char *)buf)[i]);
        }
        return count;
    }
    return -1;
}

void sys_exit(int code) {
    printf("[KERNEL] Task exited with code %d\n", code);
    // TODO: Clean up task resources
    // Switch to next task or shell
    asm volatile("hlt");
}
```

---

## 🐚 Kernel Shell

**Files**: `kernel64/shell.c`, `kernel64/shell.h`

### Shell Main Loop

```c
void shell_main(void) {
    console_clear(COLOR_BLACK);
    console_print("NUSANTARAOS64 Kernel Shell\n", COLOR_GREEN);
    console_print("Type 'bantuan' for help\n\n", COLOR_WHITE);
    
    char command[256];
    int cmd_len = 0;
    
    while (1) {
        // Print prompt
        console_print("nusantara> ", COLOR_CYAN);
        
        // Read command
        cmd_len = 0;
        while (1) {
            char c = keyboard_wait_char();  // Block for input
            
            if (c == '\n') {
                command[cmd_len] = '\0';
                console_print("\n", COLOR_WHITE);
                break;
            } else if (c == '\b') {
                if (cmd_len > 0) {
                    cmd_len--;
                    console_putchar('\b');
                }
            } else {
                command[cmd_len++] = c;
                console_putchar(c);
            }
        }
        
        // Execute command
        shell_execute(command);
    }
}

void shell_execute(const char *cmd) {
    if (strcmp(cmd, "halo") == 0) {
        shell_cmd_hello();
    } else if (strcmp(cmd, "sysinfo") == 0) {
        shell_cmd_sysinfo();
    } else if (strcmp(cmd, "bantuan") == 0) {
        shell_cmd_help();
    } else if (strcmp(cmd, "reboot") == 0) {
        shell_cmd_reboot();
    } else if (strcmp(cmd, "halt") == 0) {
        shell_cmd_halt();
    } else if (strcmp(cmd, "") == 0) {
        // Empty command
        return;
    } else {
        console_print("Command not found: ", COLOR_RED);
        console_print(cmd, COLOR_RED);
        console_print("\n", COLOR_RED);
    }
}
```

### Built-in Commands

```c
void shell_cmd_hello(void) {
    console_print("[KERNEL] Selamat datang di NusantaraOS64!\n", COLOR_GREEN);
}

void shell_cmd_sysinfo(void) {
    struct MemoryStats mem = pmm_get_stats();
    
    printf("[KERNEL] System Information\n");
    printf("  Total Memory: %ld MB\n", mem.total_bytes / (1024*1024));
    printf("  Free Memory: %ld MB\n", mem.free_bytes / (1024*1024));
    printf("  Used Memory: %ld MB\n", 
           (mem.total_bytes - mem.free_bytes) / (1024*1024));
    printf("  CPU: x86_64\n");
    printf("  Mode: 64-bit\n");
}

void shell_cmd_help(void) {
    const char *help = 
        "Available commands:\n"
        "  halo      - Print greeting\n"
        "  sysinfo   - Show system info\n"
        "  keytest   - Test keyboard\n"
        "  bantuan   - This help\n"
        "  reboot    - Reboot system\n"
        "  halt      - Shutdown\n";
    
    console_print(help, COLOR_WHITE);
}
```

---

**Last Updated**: Juni 2026  
**Version**: 1.0
