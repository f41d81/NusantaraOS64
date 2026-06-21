# Panduan Build NusantaraOS64

Dokumentasi lengkap untuk membangun NusantaraOS64 dari source code.

## 📋 Daftar Isi

- [Sistem Persyaratan](#sistem-persyaratan)
- [Setup Environment](#setup-environment)
- [Build UEFI Image](#build-uefi-image)
- [Build Bootable Media](#build-bootable-media)
- [Testing dengan QEMU](#testing-dengan-qemu)
- [Troubleshooting](#troubleshooting)

## 💻 Sistem Persyaratan

### Hardware Minimum

- **CPU**: x86-64 dengan bit PAE (Physical Address Extension)
- **RAM**: 512 MB (1GB recommended)
- **Storage**: 256 MB untuk image boot
- **BIOS**: UEFI firmware (native support)

### Software Requirements

| Tool | Version | Purpose |
|------|---------|---------|
| MinGW-w64 | 11.0+ | x86_64-w64-mingw32-gcc compiler |
| NASM | 2.14+ | Assembler untuk x86_64 |
| QEMU | 4.0+ | Emulator untuk testing |
| GNU Make | 4.0+ | Build automation |
| objcopy | 2.30+ | Binary format conversion |
| objdump | 2.30+ | Binary analysis |

### Windows Setup

#### Option A: Download Pre-configured Toolchain

1. Download [MSYS2](https://www.msys2.org/)
2. Install ke default path (`C:\msys64`)
3. Buka MSYS2 MinGW 64-bit terminal
4. Install dependencies:

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-binutils nasm make qemu
```

#### Option B: Manual Setup (Standalone)

1. Download [MinGW-w64](https://www.mingw-w64.org/)
   - Choose: x86_64, win32 threads, SEH exceptions
   - Extract ke `C:\mingw-w64`

2. Download [NASM](https://www.nasm.us/)
   - Extract ke `C:\nasm`

3. Download [QEMU](https://www.qemu.org/)
   - Install with all options
   - Default: `C:\Program Files\qemu`

4. Add ke PATH:
   - `C:\mingw-w64\bin`
   - `C:\nasm`
   - `C:\Program Files\qemu`

### Linux Setup

```bash
# Ubuntu/Debian
sudo apt-get install mingw-w64 nasm qemu-system-x86 build-essential

# Fedora
sudo dnf install mingw64-gcc nasm qemu-system-x86 make binutils

# Arch
sudo pacman -S mingw-w64-gcc nasm qemu make binutils
```

### macOS Setup

```bash
# Using Homebrew
brew install mingw-w64 nasm qemu

# Or download MinGW-w64 from: https://www.mingw-w64.org/
```

## 🔧 Setup Environment

### Verify Toolchain

```bash
# Check compiler
x86_64-w64-mingw32-gcc --version
# Expected: x86_64-w64-mingw32-gcc (GCC) 11.0+ ...

# Check assembler
nasm -version
# Expected: NASM version 2.14+ ...

# Check QEMU
qemu-system-x86_64 --version
# Expected: QEMU emulator version 4.0+ ...

# Check binutils
x86_64-w64-mingw32-objcopy --version
# Expected: GNU objcopy (GNU Binutils) ...
```

### Clone Repository

```bash
# Using Git (recommended)
git clone https://github.com/yourusername/NusantaraOS.git
cd NusantaraOS

# Or unzip source archive
unzip NusantaraOS-source.zip
cd NusantaraOS
```

### Directory Structure

```
NusantaraOS/
├── build-uefi.bat         # Main build script (Windows)
├── build-uefi.sh          # Build script (Linux/Mac)
├── Makefile               # Main makefile
├── kernel64/              # Kernel source
│   ├── Makefile
│   └── *.c, *.h, *.asm
├── uefi/                  # UEFI bootloader source
│   ├── Makefile
│   └── *.c, *.h
├── boot/                  # Legacy 32-bit bootloader
└── build/                 # Output directory (created)
    ├── obj/               # Object files
    ├── bin/               # Binaries
    └── uefi/              # UEFI output
```

## 🏗️ Build UEFI Image

### Method 1: Windows Batch Script (Recommended)

Klik dua kali atau jalankan dari command prompt:

```bash
cd D:\ProjectOS\NusantaraOS
build-uefi.bat
```

**Output yang diharapkan**:
```
Building NusantaraOS64 UEFI...
[1/5] Compiling kernel64 objects...
  kernel64.o .......................... OK
  console.o ........................... OK
  memory.o ........................... OK
  ... (semua file)
[2/5] Assembling startup code...
  startup.o .......................... OK
[3/5] Linking kernel binary...
  kernel64.elf ...................... OK
  KERNEL64.BIN ...................... OK
[4/5] Building UEFI bootloader...
  loaderx64.o ...................... OK
  BOOTX64.EFI ...................... OK
[5/5] Creating disk image...
  disk.img .......................... OK

Build completed successfully!
Output:
  - build/uefi/NUSANTARA/KERNEL64.BIN
  - build/uefi/EFI/BOOT/BOOTX64.EFI
  - build/uefi/disk.img

Next: Run test or install to USB
```

### Method 2: Manual Step-by-Step

Jika `build-uefi.bat` tidak tersedia:

#### Step 1: Compile Kernel64

```bash
mkdir -p build/obj build/bin
cd kernel64

# Compile semua C source files
x86_64-w64-mingw32-gcc -c kernel64.c -o ../build/obj/kernel64.o
x86_64-w64-mingw32-gcc -c console.c -o ../build/obj/console.o
x86_64-w64-mingw32-gcc -c memory.c -o ../build/obj/memory.o
x86_64-w64-mingw32-gcc -c paging.c -o ../build/obj/paging.o
x86_64-w64-mingw32-gcc -c gdt.c -o ../build/obj/gdt.o
x86_64-w64-mingw32-gcc -c interrupts.c -o ../build/obj/interrupts.o
x86_64-w64-mingw32-gcc -c keyboard.c -o ../build/obj/keyboard.o
x86_64-w64-mingw32-gcc -c shell.c -o ../build/obj/shell.o
x86_64-w64-mingw32-gcc -c apps.c -o ../build/obj/apps.o
x86_64-w64-mingw32-gcc -c heap.c -o ../build/obj/heap.o

# Assemble startup code
cd ..
nasm -f elf64 kernel64/startup.asm -o build/obj/startup.o
```

**Compiler Flags** (optional):
```bash
# Tambahan untuk warning/error:
-Wall -Wextra -Werror

# Optimizations:
-O2 -fno-stack-protector

# Complete command:
x86_64-w64-mingw32-gcc -c -Wall -Wextra -O2 -fno-stack-protector \
  kernel64.c -o ../build/obj/kernel64.o
```

#### Step 2: Link Kernel Binary

```bash
# Link semua object files menjadi ELF executable
x86_64-w64-mingw32-ld -T linker.ld -o build/bin/kernel64.elf \
  build/obj/startup.o \
  build/obj/kernel64.o \
  build/obj/console.o \
  build/obj/memory.o \
  build/obj/paging.o \
  build/obj/gdt.o \
  build/obj/interrupts.o \
  build/obj/keyboard.o \
  build/obj/shell.o \
  build/obj/apps.o \
  build/obj/heap.o
```

**Linker Script** (`linker.ld`):
```ld
ENTRY(kernel_main)

SECTIONS {
    . = 0xFFFFFFFF80000000;
    
    .text : AT(0x100000) {
        *(.text)
    }
    
    .data : {
        *(.data)
    }
    
    .bss : {
        *(.bss)
    }
}
```

#### Step 3: Extract Pure Binary

```bash
# Convert ELF ke raw binary (untuk kernel64.elf → KERNEL64.BIN)
x86_64-w64-mingw32-objcopy -O binary \
  build/bin/kernel64.elf \
  build/bin/KERNEL64.BIN

# Verify binary
x86_64-w64-mingw32-objdump -d build/bin/kernel64.elf | head -50
```

#### Step 4: Build UEFI Bootloader

```bash
cd uefi

# Compile UEFI bootloader
x86_64-w64-mingw32-gcc -c loaderx64.c -o ../build/obj/bootloader.o

# Link UEFI executable (different from kernel!)
x86_64-w64-mingw32-ld -shared -Bsymbolic \
  -L /path/to/uefi-lib \
  build/obj/bootloader.o \
  -o build/bin/BOOTX64.EFI

# Or use pre-built UEFI libs if available
```

#### Step 5: Create FAT32 Disk Image

```bash
# Create 256MB empty image
qemu-img create -f raw build/uefi/disk.img 256M

# Format sebagai FAT32 (Windows)
diskpart
list disk
select disk X
clean
create partition primary
format fs=fat32 quick
assign letter=Z
exit

# Format sebagai FAT32 (Linux)
sudo mkfs.vfat -F 32 -s 1 build/uefi/disk.img

# Mount dan copy files
sudo mount build/uefi/disk.img /mnt/boot
sudo mkdir -p /mnt/boot/EFI/BOOT /mnt/boot/NUSANTARA
sudo cp build/bin/BOOTX64.EFI /mnt/boot/EFI/BOOT/
sudo cp build/bin/KERNEL64.BIN /mnt/boot/NUSANTARA/
sudo umount /mnt/boot
```

## 🌐 Build Bootable Media

### USB Flash Drive (Windows)

1. **Format USB sebagai FAT32**:
   - Insert USB drive
   - Right-click → Format
   - File system: FAT32
   - Volume label: NUSANTARA
   - Quick format: checked

2. **Copy files**:
   ```
   USB:/EFI/BOOT/BOOTX64.EFI
   USB:/NUSANTARA/KERNEL64.BIN
   USB:/startup.nsh (optional)
   ```

3. **Final structure**:
   ```
   E:\ (USB)
   ├── EFI/
   │   └── BOOT/
   │       ├── BOOTX64.EFI
   │       └── BOOTX64-SHELL.EFI (fallback)
   ├── NUSANTARA/
   │   └── KERNEL64.BIN
   └── startup.nsh (optional, auto-boot)
   ```

### USB Flash Drive (Linux)

```bash
# Identifikasi USB drive
lsblk
# Contoh: /dev/sdb

# Format
sudo mkfs.vfat -F 32 /dev/sdb1

# Mount
sudo mount /dev/sdb1 /mnt/usb

# Copy files
sudo mkdir -p /mnt/usb/EFI/BOOT /mnt/usb/NUSANTARA
sudo cp build/uefi/EFI/BOOT/BOOTX64.EFI /mnt/usb/EFI/BOOT/
sudo cp build/uefi/NUSANTARA/KERNEL64.BIN /mnt/usb/NUSANTARA/

# Unmount
sudo umount /mnt/usb
```

### CD/DVD Image (ISO)

```bash
# Create ISO from build directory
mkisofs -R -J -o NusantaraOS.iso -b boot/boot.bin \
  -c boot/boot.cat -no-emul-boot -boot-load-size 4 \
  -boot-info-table build/uefi/

# Test dengan QEMU:
qemu-system-x86_64 -cdrom NusantaraOS.iso -m 2G
```

## 🧪 Testing dengan QEMU

### Quick Test (Disk Image)

```bash
# Run kernel dalam QEMU with serial output
qemu-system-x86_64 \
  -bios /path/to/OVMF.fd \
  -drive format=raw,file=build/uefi/disk.img \
  -m 2G \
  -serial stdio
```

Untuk **OVMF.fd** (UEFI firmware):
- Windows: Download dari https://github.com/tianocore/tianocore.github.io/wiki/OVMF
- Linux: `apt install ovmf` atau `dnf install edk2-ovmf`
- macOS: `brew install edk2-ovmf`

### Test dengan USB Image

```bash
# Create USB image
qemu-img create usb.img 8G
mkfs.vfat -F 32 usb.img
# ... copy files sama seperti USB flash drive

# Run
qemu-system-x86_64 \
  -bios OVMF.fd \
  -drive format=raw,file=usb.img,if=usb \
  -m 2G \
  -serial stdio
```

### Advanced QEMU Options

```bash
# Full featured test
qemu-system-x86_64 \
  -bios /path/to/OVMF.fd \
  -drive format=raw,file=disk.img \
  -m 4G \
  -smp 2 \
  -enable-kvm \
  -serial file:serial.log \
  -serial stdio \
  -nographic \
  -monitor stdio
```

| Option | Purpose |
|--------|---------|
| `-bios` | UEFI firmware file |
| `-drive` | Disk image |
| `-m 4G` | RAM allocation |
| `-smp 2` | Multi-core (2 cores) |
| `-enable-kvm` | Hardware acceleration (Linux only) |
| `-serial` | Serial port (debug/output) |
| `-nographic` | Disable GUI, text mode only |
| `-monitor` | QEMU monitor untuk control |
| `-S` | Start paused (untuk debugging) |
| `-gdb` | Enable GDB debugging |

### Serial Output Logging

```bash
# Log serial output ke file
qemu-system-x86_64 \
  -bios OVMF.fd \
  -drive format=raw,file=disk.img \
  -serial file:serial.log \
  -nographic

# Tail logfile in real-time
tail -f serial.log
```

### Debugging dengan GDB

```bash
# Terminal 1: Start QEMU with GDB server
qemu-system-x86_64 \
  -bios OVMF.fd \
  -drive format=raw,file=disk.img \
  -S \
  -gdb tcp::1234

# Terminal 2: Connect GDB
x86_64-w64-mingw32-gdb build/bin/kernel64.elf
(gdb) target remote localhost:1234
(gdb) break kernel_main
(gdb) continue
(gdb) stepi   # step one instruction
(gdb) info registers
(gdb) x/10i $rip  # disassemble at RIP
```

## 🐛 Troubleshooting

### Problem: Compiler tidak ditemukan

**Symptom**: `x86_64-w64-mingw32-gcc: command not found`

**Solution**:
```bash
# Add to PATH
export PATH="$PATH:/path/to/mingw-w64/bin"

# Or use full path
/path/to/mingw-w64/bin/x86_64-w64-mingw32-gcc --version
```

### Problem: NASM error: unrecognized opcode

**Symptom**:
```
startup.asm:10: error: unrecognized opcode `mov'
```

**Solution**:
- Ensure architecture is set in NASM: `nasm -f elf64`
- Check syntax: 64-bit registers (RAX, not EAX for some contexts)

### Problem: Linker script errors

**Symptom**:
```
build/obj/kernel64.o:(.text+0x...) relocation against symbol 'function'
which may bind externally used when building a shared object
```

**Solution**:
- Add `-fPIE` to compiler flags
- Check linker script addresses
- Ensure entry point matches

### Problem: Kernel tidak boot di QEMU

**Symptom**: Black screen, hang, atau reboot loop

**Solution**:
1. Check serial output:
   ```bash
   # Jalan dengan serial output
   qemu-system-x86_64 -serial stdio -nographic ...
   ```

2. Check log files:
   ```bash
   tail build/qemu_serial*.log
   ```

3. Verify boot sequence:
   - BOOTX64.EFI loaded?
   - KERNEL64.BIN found?
   - GDT/IDT initialized?
   - Check PROJECT_STATUS.md untuk known issues

### Problem: Memory addressing errors

**Symptom**:
```
kernel64.o:(.text+0x...): relocation R_X86_64_32 against symbol
cannot be used when making a PIE executable
```

**Solution**:
- Use appropriate memory model
- Check linker script: address calculation
- May need to adjust kernel load address

### Problem: Disk image won't boot

**Symptom**: UEFI menu tidak terbaca, "Boot failure"

**Solution**:
1. Verify file structure:
   ```bash
   # Mount image (Linux)
   sudo mount -t vfat disk.img /mnt/test
   ls -la /mnt/test/EFI/BOOT/
   ```

2. Check FAT32 integrity:
   ```bash
   fsck.vfat -n disk.img
   ```

3. Recreate disk image:
   ```bash
   rm disk.img
   qemu-img create disk.img 256M
   # Format dan copy ulang
   ```

## 📚 Reference

- [linker.ld](linker.ld) - Linker script
- [build-uefi.bat](build-uefi.bat) - Build batch script
- [Makefile](Makefile) - GNU Makefile
- [ARCHITECTURE.md](ARCHITECTURE.md) - System design

---

**Last Updated**: Juni 2026
