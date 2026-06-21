# NusantaraOS64

This repository contains the NusantaraOS64 kernel and UEFI boot components.

Contents:
- `kernel64/` - 64-bit kernel source
- `kernel/` - 32-bit/legacy kernel code
- `uefi/` - UEFI loader sources
- `tools/` - helper scripts
- `build-uefi.bat` - build script for UEFI image

Note: `build/` and large binary/artifact files are excluded via `.gitignore`.

To publish to GitHub (if `gh` CLI is installed and authenticated):
```
gh repo create NusantaraOS64 --public --source . --remote origin --push --confirm
```

Or create a remote repository on GitHub and run:
```
git remote add origin https://github.com/<your-username>/NusantaraOS64.git
git push -u origin main
```
# NusantaraOS64 - Sistem Operasi Mandiri x86_64

[![Status](https://img.shields.io/badge/Status-67%25%20Progress-orange)](#progress)
[![Language](https://img.shields.io/badge/Language-C%2C%20ASM-blue)](#teknologi)

## 📋 Daftar Isi

- [Pengenalan](#pengenalan)
- [Visi dan Tujuan](#visi-dan-tujuan)
- [Fitur Utama](#fitur-utama)
- [Status Proyek](#status-proyek)
- [Struktur Direktori](#struktur-direktori)
- [Panduan Memulai](#panduan-memulai)
- [Komponen Sistem](#komponen-sistem)
- [Rencana Pengembangan](#rencana-pengembangan)

## 🎯 Pengenalan

**NusantaraOS64** adalah sistem operasi 64-bit open-source yang dibangun dari nol, dirancang untuk platform x86_64 dengan boot UEFI. Proyek ini bertujuan menciptakan sistem operasi yang mandiri, dapat melakukan self-hosting, dan dilengkapi dengan runtime Python serta GUI berbasis framebuffer.

Nama "Nusantara" dipilih karena mengacu pada kepulauan Indonesia, mencerminkan semangat kolaboratif dan inovasi lokal.

## 🔮 Visi dan Tujuan

### Target Akhir

NusantaraOS64 ditargetkan menjadi OS mandiri dengan spesifikasi:

- ✅ **Boot UEFI native** - Memanfaatkan standar UEFI modern
- ✅ **Kernel 64-bit sendiri** - Kernel independen yang tidak bergantung pada UEFI setelah boot
- 🔄 **Driver lengkap**:
  - Input (PS/2, USB keyboard)
  - Grafis (Framebuffer, GPU dasar)
  - Storage (AHCI/NVMe)
  - Filesystem (FAT32, ext4-like)
- 🔄 **Userspace & Process Model** - Manajemen proses dan isolasi memori per-process
- ⏳ **Python Runtime** - Runtime Python atau Python-like untuk aplikasi tingkat tinggi
- ⏳ **GUI Framework** - GUI toolkit berbasis framebuffer yang dikendalikan Python
- ⏳ **Self-hosting** - Mampu mengembangkan, build, dan menjalankan dirinya sendiri dari dalam OS

## ✨ Fitur Utama

### Saat Ini Tersedia ✅

| Fitur | Status | Detail |
|-------|--------|--------|
| UEFI Boot | ✅ | Native UEFI x86_64 loader |
| 64-bit Kernel | ✅ | Kernel mode x86_64 |
| Console Framebuffer | ✅ | Output berbasis video memory |
| Serial Debug | ✅ | Debug console via COM port |
| Memory Manager | ✅ | Physical memory manager dengan bitmap |
| Paging | ✅ | Identity paging 2MB/4KB |
| GDT/TSS | ✅ | Global Descriptor Table & Task State Segment |
| Interrupt/Exception | ✅ | IDT dengan 32 exception handler |
| Timer (PIT) | ✅ | Programmable Interval Timer |
| Keyboard (PS/2) | ✅ | Interrupt-driven PS/2 keyboard |
| Syscall ABI | ✅ | Ring-0/Ring-3 syscall interface (x64 Microsoft ABI) |
| Basic Task | ✅ | Task skeleton & task switching minimal |
| Kernel Shell | ✅ | Shell interaktif dalam kernel |

### Dalam Pengembangan 🔄

- FAT32 filesystem reader
- Storage driver (AHCI/NVMe)
- USB controller (xHCI)
- Userspace runtime
- Python interpreter
- GUI framework
- Command utilities

### Rencana Masa Depan 📋

- Filesystem permissions & protection
- Multi-core support
- Virtual memory per-process
- Networking stack
- Self-hosting toolchain

## 📊 Status Proyek

### Progress Keseluruhan: **67%**

```
Fondasi & Boot:       ████████░░ 80%
Memory Management:    ███████░░░ 70%
Interrupt/Exception:  ████████░░ 80%
Task Management:      ██░░░░░░░░ 20%
Filesystem:           █░░░░░░░░░  5%
Userspace/Runtime:    ░░░░░░░░░░  0%
GUI/Applications:     ░░░░░░░░░░  0%
Self-hosting:         ░░░░░░░░░░  0%
```

### Pencapaian Terbaru (Juni 2026)

✅ UEFI loader berhasil memuat kernel 64-bit  
✅ Keluar dari UEFI Boot Services dan masuk kernel  
✅ Console framebuffer dan serial debug aktif  
✅ Memory mapping dari UEFI berhasil diparsing  
✅ Paging identity-mapped untuk kernel  
✅ Ring-3 syscall `SYS_WRITE` berhasil dijalankan  
✅ Task switching minimal untuk user-mode keluar  
✅ Exception handler untuk diagnostik fault  

### Kendala Utama Saat Ini

- ⚠️ Jalur userspace belum sepenuhnya stabil
- ⚠️ Task switching masih minimal (tidak semua register disimpan)
- ⚠️ Paging masih identity-mapped (belum per-process isolation)
- ⚠️ Belum ada filesystem driver
- ⚠️ Belum ada runtime Python/userspace apps

## 📁 Struktur Direktori

```
NusantaraOS/
├── README.md                    # File ini
├── PROJECT_STATUS.md           # Status terperinci proyek
├── UEFI-README.md             # Panduan UEFI boot
├── ARCHITECTURE.md            # Dokumentasi arsitektur
├── BUILD_GUIDE.md             # Panduan build
├── DEVELOPMENT.md             # Panduan development
│
├── boot/                       # Legacy bootloader (32-bit)
│   └── boot.asm               # Boot code 32-bit
│
├── kernel/                    # Kernel 32-bit (legacy)
│   ├── kernel.c               # Kernel main
│   ├── shell.c/h              # Shell kernel
│   ├── vga.c/h                # Video mode
│   ├── keyboard.c/h           # PS/2 keyboard
│   └── app.c/h                # Test apps
│
├── kernel64/                  # Kernel 64-bit (aktif)
│   ├── kernel64.c            # Entry point kernel
│   ├── console.c/h           # Framebuffer console
│   ├── memory.c/h            # Physical memory manager
│   ├── paging.c/h            # Virtual memory & paging
│   ├── gdt.c/h               # Global Descriptor Table
│   ├── interrupts.c/h        # IDT & interrupt handlers
│   ├── keyboard.c/h          # PS/2 keyboard input
│   ├── shell.c/h             # Kernel shell
│   ├── apps.c/h              # Test applications
│   ├── heap.c/h              # Memory allocator
│   └── syscalls.c/h          # System call handlers
│
├── uefi/                      # UEFI bootloader
│   ├── loaderx64.c           # UEFI loader (stage 2)
│   └── uefi_*.c              # UEFI utilities
│
├── tools/                     # Development tools
│   ├── build scripts
│   └── debugging tools
│
├── build/                     # Output direktori
│   ├── uefi/                  # UEFI output
│   │   ├── EFI/BOOT/
│   │   └── NUSANTARA/KERNEL64.BIN
│   └── *.txt                  # Log & dump files
│
└── NusantaraOS.img            # Image bootable legacy

```

## 🚀 Panduan Memulai

### Prasyarat

- **Compiler**: `x86_64-w64-mingw32-gcc` (untuk Windows)
- **Assembler**: `nasm`
- **Build tools**: `make`, `objcopy`, `objdump`
- **Emulator**: QEMU with UEFI support
- **Disk tools**: QEMU `qemu-img`

### Quick Start

#### 1. Build UEFI Image

```bash
cd D:\ProjectOS\NusantaraOS
build-uefi.bat
```

Output:
```
build/uefi/EFI/BOOT/BOOTX64.EFI
build/uefi/NUSANTARA/KERNEL64.BIN
```

#### 2. Jalankan di QEMU

```bash
qemu-system-x86_64 -bios /path/to/OVMF.fd \
  -drive format=raw,file=build/uefi/disk.img \
  -serial stdio \
  -m 2G
```

#### 3. Interact dengan Kernel

Setelah boot, kernel akan menampilkan menu:

```
NUSANTARAOS64
Ventoy-style menu:
  (typing)  - Test typing
  (notes)   - Notepad
  (sysinfo) - System info
  (keytest) - Keyboard test
  (halo)    - Hello message
  (bantuan) - Help
  (reboot)  - Reboot
  (halt)    - Shutdown
```

### Instalasi di USB Flash Drive

1. Format USB sebagai FAT32
2. Copy struktur dari `build/uefi/`:
   ```
   USB:/EFI/BOOT/BOOTX64.EFI
   USB:/NUSANTARA/KERNEL64.BIN
   ```
3. Boot dari UEFI menu

## 🔧 Komponen Sistem

### Memory Management
- **PMM (Physical Memory Manager)**: Menggunakan bitmap dari UEFI memory map
- **Heap**: Simple allocator untuk struktur data
- **Paging**: Identity mapping saat ini, akan dirancang per-process

**File**: `kernel64/memory.c`, `kernel64/paging.c`

### Interrupt & Exception
- **IDT**: Interrupt Descriptor Table dengan 256 entries
- **Exception Handlers**: 32 built-in exception handlers
- **IRQ Handlers**: Timer (IRQ0), Keyboard (IRQ1)
- **Syscalls**: x64 Microsoft ABI compatible

**File**: `kernel64/interrupts.c`

### Keyboard Input
- **PS/2 Driver**: Interrupt-driven keyboard handling
- **Scan Code**: US QWERTY mapping
- **Shell Integration**: Input command ke kernel shell

**File**: `kernel64/keyboard.c`

### Task Management
- **Task Structure**: PCB (Process Control Block) minimal
- **Task Switching**: Stack switch dengan minimal context
- **Ring-3 Support**: Sudah bisa execute user mode via gate descriptor

**File**: `kernel64/apps.c` (task creation), syscalls

### Console Output
- **Framebuffer**: 1024x768 VESA framebuffer
- **VGA Text Mode**: Fallback text output
- **Serial Debug**: COM1 for debugging

**File**: `kernel64/console.c`

## 📈 Rencana Pengembangan

### Phase 1: Stabilisasi Userspace (Maret 2026 - Sekarang)
- ✅ Ring-3 syscall write
- 🔄 Full context switch save/restore
- 🔄 TSS & RSP0 per-task
- ⏳ Scheduler timer-driven

### Phase 2: Filesystem (Mei 2026 - Juni 2026)
- ⏳ FAT32 reader (read-only)
- ⏳ Command: `ls`, `cat`, `load`
- ⏳ Storage driver AHCI

### Phase 3: Runtime & GUI (Juli 2026 - Agustus 2026)
- ⏳ MicroPython atau Python-like runtime
- ⏳ GUI framework framebuffer
- ⏳ System utilities dalam Python

### Phase 4: Self-hosting (September 2026 - ...)
- ⏳ Compiler portabel
- ⏳ Editor source code
- ⏳ Build tools dalam OS
- ⏳ Self-compilation

## 📚 Dokumentasi Lanjutan

- **[ARCHITECTURE.md](ARCHITECTURE.md)** - Desain arsitektur detail
- **[BUILD_GUIDE.md](BUILD_GUIDE.md)** - Panduan build lengkap
- **[DEVELOPMENT.md](DEVELOPMENT.md)** - Setup development & contribution
- **[KERNEL64_COMPONENTS.md](KERNEL64_COMPONENTS.md)** - Dokumentasi komponen kernel64
- **[PROJECT_STATUS.md](PROJECT_STATUS.md)** - Status terperinci & roadmap
- **[UEFI-README.md](UEFI-README.md)** - Dokumentasi UEFI boot

## 🔗 Resources Eksternal

- [UEFI Specification](https://uefi.org/specifications) - Official UEFI specs
- [x86-64 ABI](https://en.wikipedia.org/wiki/X86_calling_conventions#x86-64_calling_conventions) - Calling conventions
- [OSDev Wiki](https://wiki.osdev.org/) - OS development resources
- [QEMU Documentation](https://www.qemu.org/documentation/) - QEMU emulator docs

## 🤝 Kontribusi

Kontribusi sangat diterima! Untuk berkontribusi:

1. Fork repository
2. Buat branch feature (`git checkout -b feature/AmazingFeature`)
3. Commit changes (`git commit -m 'Add some AmazingFeature'`)
4. Push ke branch (`git push origin feature/AmazingFeature`)
5. Buka Pull Request

Lihat [DEVELOPMENT.md](DEVELOPMENT.md) untuk detail setup development.

## 📝 Lisensi

Proyek ini dilisensikan di bawah MIT License - lihat file [LICENSE](LICENSE) untuk detail.

## 📧 Kontak & Support

Untuk pertanyaan, saran, atau laporan bug:

- Buat issue di GitHub
- Kontak maintainer
- Diskusi di forum OS development

---

**Last Updated**: Juni 2026  
**Current Version**: 0.67 (67% progress)  
**Active Development**: Yes ✅
