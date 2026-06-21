# NusantaraOS64 - Ringkasan Tujuan, Status, dan Rencana

Tanggal pembaruan: 20 Juni 2026

## Visi Akhir

NusantaraOS64 ditargetkan menjadi OS mandiri x86_64 UEFI dengan:

- Boot UEFI native.
- Kernel sendiri, bukan bergantung pada UEFI setelah boot.
- Driver input, grafis, storage, dan filesystem.
- Userspace/process model.
- Runtime Python atau Python-like runtime awal.
- GUI utama yang ditulis atau dikendalikan Python.
- Tahap self-hosting: mampu mengedit, build, menjalankan tool, dan mengembangkan dirinya sendiri dari dalam NusantaraOS64.

## Status Proyek Terakhir

- Loader UEFI (`uefi/loaderx64.c`) sudah mampu memuat `NUSANTARA/KERNEL64.BIN`, keluar dari UEFI Boot Services, dan masuk ke kernel 64-bit.
- Kernel sudah memiliki console framebuffer, serial debug, heap, PMM awal, identity paging, GDT, TSS, IDT/exception handler, timer PIT/PIC, keyboard PS/2 interrupt-driven, task skeleton, syscall skeleton, shell kernel, dan app test/debug.
- Blocker paging sebelumnya sudah maju: QEMU log menunjukkan kernel berhasil melewati `CR3 loaded`, `CR0 set`, dan `Paging: Enabled (CR0.PG=1)`.
- Setelah perbaikan ABI syscall, ring-3 test berhasil mencetak pesan `[USER] Hello from ring 3!` lewat syscall write.
- Build UEFI terakhir sukses menghasilkan `build\uefi\NUSANTARA\KERNEL64.BIN`, `BOOTX64.EFI`, dan layout UEFI.

## Persentase Kemajuan terhadap Visi Akhir

Perkiraan saat ini: **67%**.

Alasannya: fondasi boot UEFI, memory manager awal, paging, GDT/TSS, IDT/exception, timer, keyboard PS/2, task skeleton, dan syscall awal sudah tersedia. Namun filesystem, storage driver, USB/xHCI, userspace matang, runtime Python, GUI Python, dan self-hosting belum tersedia.

## Tindakan Terbaru

- Physical memory manager berbasis bitmap dari UEFI conventional memory dipindahkan ke `kernel64/memory.c`.
- `kernel64/paging.c` diarahkan memakai PMM untuk alokasi page table.
- Perhitungan identity mapping diperbaiki agar PML4/PDPT mengikuti ukuran 512 GB/1 GB dengan lebih benar.
- Page fault handler ditambah output `CR2` dan decoding error code.
- Callback IRQ timer dan keyboard dibetulkan agar bukan lagi fungsi `__attribute__((interrupt))` yang dipanggil sebagai fungsi biasa.
- Syscall handler dibetulkan untuk ABI Microsoft x64 yang dipakai `x86_64-w64-mingw32-gcc`.
- Task switch balik ke kernel dibuat minimal untuk jalur `sys_exit -> kernel_resume`.

## Kendala Utama Saat Ini

- Jalur userspace masih belum stabil penuh. Ring-3 sudah bisa menjalankan syscall write, tetapi jalur keluar task menuju shell masih perlu diverifikasi ulang setelah fix task switch terakhir.
- Task switching masih minimal dan belum menyimpan/memulihkan semua register secara penuh.
- Paging masih identity mapped dan belum menyediakan isolasi memory per process.
- Permission page table masih terlalu longgar untuk mendukung eksperimen ring-3 awal.
- Output serial untuk beberapa nilai hex masih kurang rapi karena ada karakter `NUL` pada log.
- Workflow QEMU/serial log perlu dirapikan agar proses headless tidak tertinggal dan mengunci file log.

## Yang Belum Dikerjakan / Belum Selesai

- Verifikasi final boot mencapai shell setelah user-mode `SYS_EXIT`.
- Context switch penuh dan scheduler timer-driven.
- TSS/RSP0 per task yang matang.
- Page table per process dan permission kernel/user yang aman.
- FAT32 reader read-only.
- Command filesystem seperti `ls`, `cat`, `load`, dan `run`.
- Storage driver AHCI/NVMe atau minimal jalur disk bootloader yang lebih rapi.
- USB keyboard/xHCI.
- Userspace shell sungguhan.
- Runtime Python-like atau MicroPython port.
- GUI/window manager framebuffer dan API GUI untuk Python.
- Tooling self-hosting.

## Rencana Selanjutnya

1. Ulang QEMU test setelah fix task switch dan pastikan `sys_exit -> kernel_resume -> shell` tidak fault.
2. Rapikan `console_print_hex()` dan serial logging.
3. Stabilkan task switch minimal sebelum memperluas scheduler.
4. Tambahkan test exception terkontrol untuk invalid opcode/page fault.
5. Implementasikan FAT32 reader read-only.
6. Tambahkan command awal `ls`, `cat`, `load`.
7. Lanjutkan ke USB/xHCI setelah filesystem dasar mulai berguna.

## Milestone Dekat

```text
1. Verifikasi sys_exit -> kernel_resume -> shell
2. Rapikan debug serial dan exception diagnostics
3. Stabilkan task switching dasar
4. FAT32 file reader
5. Command ls/cat/load
6. USB keyboard/xHCI
7. Syscall filesystem awal
8. Python-like runtime kecil
9. Framebuffer GUI toolkit
```

## Kesimpulan

NusantaraOS64 sudah bergerak dari demo bootable menuju kernel OS eksperimental yang lebih nyata. Fondasi memory manager, interrupt/exception, paging, dan syscall awal sudah mulai terbentuk. Fokus berikutnya adalah menstabilkan jalur userspace sampai kembali ke shell, lalu masuk ke filesystem FAT32 sebagai pijakan untuk runtime dan GUI.
