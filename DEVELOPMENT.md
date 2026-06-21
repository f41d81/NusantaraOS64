# Panduan Development NusantaraOS64

Dokumentasi untuk setup development environment dan berkontribusi ke proyek NusantaraOS64.

## 📋 Daftar Isi

- [Development Environment](#development-environment)
- [Coding Standards](#coding-standards)
- [Workflow Development](#workflow-development)
- [Testing & Debugging](#testing--debugging)
- [Code Review Process](#code-review-process)
- [Contribution Guidelines](#contribution-guidelines)
- [Common Tasks](#common-tasks)

## 🛠️ Development Environment

### Recommended IDE/Editors

1. **Visual Studio Code**
   ```bash
   # Install extensions
   - C/C++ (Microsoft)
   - x86 and x86_64 Assembly (HookyQR)
   - Makefile Tools (Microsoft)
   - Hex Editor (Microsoft)
   ```

2. **CLion** (IntelliJ)
   - Native support untuk C/Asm
   - Integrated debugging
   - Good refactoring tools

3. **Vim/Neovim** (untuk Linux enthusiasts)
   ```bash
   # Install plugins
   - clangd (C/C++ language server)
   - ALE (linting)
   - coc-clangd (completion)
   ```

### VS Code Configuration

File: `.vscode/settings.json`

```json
{
  "editor.defaultFormatter": "clang-format",
  "[c]": {
    "editor.defaultFormatter": "clang-format",
    "editor.formatOnSave": true
  },
  "[cpp]": {
    "editor.defaultFormatter": "clang-format",
    "editor.formatOnSave": true
  },
  "C_Cpp.intelliSenseEngine": "Tag Parser",
  "C_Cpp.includePath": [
    "${workspaceFolder}/kernel64",
    "${workspaceFolder}/uefi",
    "${workspaceFolder}/boot"
  ]
}
```

File: `.vscode/launch.json`

```json
{
  "version": "0.2.0",
  "configurations": [
    {
      "name": "GDB Attach to QEMU",
      "type": "gdb",
      "request": "attach",
      "target": "localhost:1234",
      "program": "${workspaceFolder}/build/bin/kernel64.elf",
      "preLaunchTask": "qemu-debug"
    }
  ]
}
```

### Project Layout Best Practices

```
NusantaraOS/
├── .git/                 # Git repository
├── .vscode/              # VS Code configuration
├── .github/
│   └── workflows/        # CI/CD pipelines
├── docs/                 # Additional documentation
├── kernel64/
│   └── Makefile          # Kernel build rules
├── uefi/
│   └── Makefile          # UEFI build rules
├── tests/                # Unit tests
│   ├── test_memory.c
│   ├── test_paging.c
│   └── Makefile
├── Makefile              # Root makefile
├── build-uefi.bat        # Windows build script
├── build-uefi.sh         # Linux/Mac build script
└── README.md
```

## 💻 Coding Standards

### C Code Style

#### Naming Conventions

```c
// Variables: snake_case
int total_memory;
uint64_t page_table_address;

// Functions: snake_case
void initialize_kernel();
uint32_t get_memory_size();

// Constants: UPPER_SNAKE_CASE
#define MAX_TASKS 256
#define PAGE_SIZE 4096

// Structs/Unions: PascalCase
struct MemoryBlock {
    void *address;
    size_t size;
};

// Enums: PascalCase (type) + UPPER_SNAKE_CASE (values)
enum TaskState {
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED
};

// Typedefs: PascalCase (with _t suffix for types)
typedef struct {
    uint64_t base;
    uint64_t limit;
} SegmentDescriptor_t;
```

#### Formatting

```c
// Max line length: 100 characters
// Indentation: 4 spaces (no tabs)

// Braces: K&R style
void function() {
    if (condition) {
        // do something
    }
}

// Function signature
void long_function_name(
    int parameter1,
    int parameter2,
    int parameter3);

// Multi-line statements
if (condition1 &&
    condition2 &&
    condition3) {
    // ...
}
```

#### Documentation Comments

```c
/**
 * Brief description (one line)
 *
 * Detailed description explaining what the function does,
 * any important notes, or caveats.
 *
 * @param param1  Description of first parameter
 * @param param2  Description of second parameter
 * @return        Description of return value
 *
 * @note          Any important notes about usage
 * @warning       Any warnings or gotchas
 *
 * Example:
 *   void *ptr = memory_allocate(1024);
 *   // ... use ptr
 *   memory_free(ptr);
 */
void *memory_allocate(size_t size);
```

#### Function Documentation Example

```c
/**
 * Allocate physical memory from the PMM
 *
 * Allocates a single page (4KB) from the physical memory manager.
 * The returned address is guaranteed to be page-aligned.
 *
 * @return        Physical address of allocated page, or NULL on failure
 *
 * @note          Panics if no memory available (future: might block)
 *
 * @see           pmm_free_page()
 */
void *pmm_alloc_page(void);
```

### Assembly Code Style

```asm
; Comments: semicolon at line start
; Max 100 chars per line

section .text
    ; Function labels: lowercase with underscores
    global kernel_main
kernel_main:
    ; Indentation: 4 spaces for instructions
    mov rax, 0x123456
    mov [rsi], rax
    
    ; Meaningful labels
    .loop:
        cmp rcx, 0
        je .exit
        dec rcx
        jmp .loop
    
    .exit:
        ret

; Data section
section .data
    ; Constants: UPPER_SNAKE_CASE
    kernel_version: dq 1
    max_processes: dd 256
```

### Header Files

```c
/**
 * @file memory.h
 * @brief Memory management interface
 * @version 1.0
 * @date June 2026
 *
 * Contains declarations for physical and virtual memory management.
 */

#ifndef KERNEL_MEMORY_H
#define KERNEL_MEMORY_H

#include <stdint.h>
#include <stddef.h>

/* ============ Physical Memory Manager ============ */

/**
 * Allocate a single page from PMM
 * @return Physical address or NULL
 */
void *pmm_alloc_page(void);

/**
 * Free a previously allocated page
 * @param addr Physical address to free
 */
void pmm_free_page(void *addr);

/* ============ Virtual Memory / Paging ============ */

/**
 * Enable paging and set up page tables
 */
void paging_init(void);

#endif // KERNEL_MEMORY_H
```

## 🔄 Workflow Development

### 1. Create Feature Branch

```bash
# Create dan checkout branch
git checkout -b feature/your-feature-name

# Contoh nama branch:
# feature/ps2-interrupt-handler
# bugfix/page-fault-handling
# docs/kernel-architecture
# refactor/memory-allocator
```

### 2. Edit Code

```bash
# Edit file dalam IDE
# Run tests sebelum commit

# Keep commits atomic and logical
```

### 3. Build & Test

```bash
# Build semua
make clean
make

# Test specific component
make test-memory
make test-paging

# Run di QEMU
make qemu-test

# Check serial output
tail -f build/qemu_serial.log &
```

### 4. Commit Changes

```bash
# Stage changes
git add kernel64/memory.c kernel64/memory.h

# Commit dengan deskriptif message
git commit -m "feat: improve PMM page allocation

- Implement faster page search using bitmap optimization
- Add statistics tracking for allocated pages
- Document edge cases in memory.h

Fixes #42"
```

#### Commit Message Format

```
<type>(<scope>): <subject>

<body>

<footer>
```

Types: `feat`, `fix`, `refactor`, `test`, `docs`, `style`, `perf`, `chore`
Scopes: `kernel64`, `uefi`, `boot`, `build`, `test`, `docs`

```bash
# Contoh
git commit -m "refactor(kernel64): consolidate memory init functions

Merge separate PMM and paging init into single memory_init()
to reduce code duplication and improve startup sequence clarity."
```

### 5. Push & Create Pull Request

```bash
# Push branch
git push origin feature/your-feature-name

# Create PR di GitHub
# Fill in template dengan:
# - Deskripsi perubahan
# - Testing yang dilakukan
# - Links ke issues
```

## 🧪 Testing & Debugging

### Unit Tests

```c
// File: tests/test_memory.c

#include <stdio.h>
#include "../kernel64/memory.h"

void test_pmm_alloc() {
    printf("[TEST] PMM allocation...");
    
    void *ptr = pmm_alloc_page();
    if (ptr == NULL) {
        printf(" FAILED\n");
        return;
    }
    
    printf(" OK\n");
}

int main() {
    test_pmm_alloc();
    return 0;
}
```

Compile & run:
```bash
gcc tests/test_memory.c -I. -o build/test_memory
./build/test_memory
```

### Integration Tests

```bash
# Run di QEMU dan check output
make qemu-test 2>&1 | grep -E "PASS|FAIL"
```

### Debug dengan GDB

```bash
# Terminal 1: Start QEMU dengan GDB server
make qemu-debug

# Terminal 2: Connect GDB
gdb -ex "target remote localhost:1234" \
    -ex "symbol-file build/bin/kernel64.elf" \
    -ex "break kernel_main" \
    -ex "continue"
```

GDB Commands:
```
(gdb) break kernel_main          # Set breakpoint
(gdb) continue                   # Continue execution
(gdb) next                       # Step over
(gdb) step                       # Step into
(gdb) stepi                      # Step one instruction
(gdb) info registers             # Show registers
(gdb) x/10x $rsp                 # Examine memory at RSP
(gdb) disassemble kernel_main    # Disassemble function
(gdb) bt                         # Backtrace
(gdb) print variable             # Print variable value
```

### Serial Log Analysis

```bash
# Monitor serial output real-time
tail -f build/qemu_serial.log

# Search untuk errors
grep -i "error\|exception\|fault" build/qemu_serial.log

# Count messages
grep "DEBUG" build/qemu_serial.log | wc -l
```

### Memory Debugging

```c
// Add di kernel64.c untuk memory dump
void debug_memory_map() {
    printf("=== Memory Map ===\n");
    printf("PMM bitmap: 0x%lx\n", (uint64_t)pmm_bitmap);
    printf("Kernel heap: 0x%lx - 0x%lx\n", heap_start, heap_end);
    printf("Page tables: 0x%lx\n", (uint64_t)pml4);
}

// Call saat startup
kernel_main() {
    // ...
    debug_memory_map();
}
```

## ✅ Code Review Process

### Self Review (Sebelum Push)

```bash
# Check formatting
clang-format -i kernel64/*.c kernel64/*.h

# Check untuk obvious bugs
cppcheck kernel64/

# Verify build
make clean && make

# Test locally
make qemu-test
```

### GitHub Pull Request Review

1. **Automated Checks** (CI/CD)
   - Build test
   - Code formatting
   - Static analysis

2. **Manual Review**
   - Code logic correctness
   - Performance implications
   - Documentation completeness
   - Test coverage

3. **Reviewer Checklist**
   ```
   - [ ] Code follows style guide
   - [ ] No obvious bugs or logic errors
   - [ ] Functions properly documented
   - [ ] No unnecessary complexity
   - [ ] Tests added/updated
   - [ ] Commit messages clear
   ```

4. **Addressing Feedback**
   ```bash
   # Make changes
   git add .
   git commit -m "Address review feedback"
   git push origin feature/your-feature-name
   
   # No force-push needed, review can see all commits
   ```

## 📝 Contribution Guidelines

### Before Starting

1. **Check existing issues** - Don't duplicate work
2. **Comment on issue** - Claim task
3. **Discuss major changes** - In issues/discussions first
4. **Read ARCHITECTURE.md** - Understand system design

### Contribution Checklist

- [ ] Feature works correctly in QEMU
- [ ] No compiler warnings
- [ ] Code formatted properly
- [ ] Functions documented
- [ ] Tests added/passed
- [ ] Commit messages clear
- [ ] PR description complete

### Bug Reports

```markdown
### Description
Brief description of the bug

### Reproduction Steps
1. Step 1
2. Step 2
3. Result

### Expected Behavior
What should happen

### Actual Behavior
What actually happened

### Logs
```
(paste serial.log or qemu output)
```

### Environment
- OS: [Windows/Linux/macOS]
- Compiler: [x86_64-w64-mingw32-gcc version]
- QEMU: [version]
```

### Feature Requests

```markdown
### Description
Describe the feature

### Motivation
Why is this feature needed?

### Implementation Approach
(Optional) How might this be implemented?

### Alternatives
Any alternatives considered?
```

## 🎯 Common Tasks

### Add New Syscall

1. **Define syscall number** di `kernel64/interrupts.h`:
   ```c
   #define SYS_NEWCALL  42
   ```

2. **Implement handler** di `kernel64/interrupts.c`:
   ```c
   long sys_newcall(long arg1, long arg2) {
       // Implementation
       return result;
   }
   ```

3. **Add ke syscall dispatcher**:
   ```c
   case SYS_NEWCALL:
       return sys_newcall(arg1, arg2);
   ```

4. **Test dari userspace** di `kernel64/apps.c`:
   ```c
   long newcall(long arg1, long arg2) {
       long ret;
       asm volatile("int $0x30"
           : "=a"(ret)
           : "c"(SYS_NEWCALL), "d"(arg1), "r"(arg2));
       return ret;
   }
   ```

### Add New Component

1. Create header file: `kernel64/newcomponent.h`
2. Create source file: `kernel64/newcomponent.c`
3. Add declarations to `kernel64.h`
4. Call initialization dari `kernel_main()`
5. Add to Makefile
6. Document in ARCHITECTURE.md

### Debug Serial Output

```c
// Add di kernel64/console.c

/**
 * Print hex value untuk debugging
 */
void debug_hex(const char *label, uint64_t value) {
    printf("[DEBUG] %s: 0x%016lx\n", label, value);
}

// Usage:
debug_hex("CR3", get_cr3());
debug_hex("Memory available", pmm_get_free_pages());
```

### Performance Profiling

```bash
# Count function calls
objdump -d build/bin/kernel64.elf | \
    grep "call" | wc -l

# Find hot functions
gprof build/bin/kernel64.elf gmon.out
```

---

**Last Updated**: Juni 2026  
**Maintainer**: NusantaraOS Team
