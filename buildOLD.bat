@echo off
echo ================================================
echo   NusantaraOS - Build Script (MSYS2 UCRT64)
echo ================================================

:: ── SET PATH KE UCRT64 ──────────────────────────
set MSYS2=C:\msys64\ucrt64\bin
set MSYS2USR=C:\msys64\usr\bin
set PATH=%MSYS2%;%MSYS2USR%;%PATH%

:: ── VERIFIKASI TOOLS ────────────────────────────
echo [CHECK] Memeriksa tools...

where gcc >nul 2>&1
if errorlevel 1 (
    echo.
    echo [ERROR] gcc tidak ditemukan di %MSYS2%
    echo Buka MSYS2 UCRT64 lalu jalankan:
    echo   pacman -S mingw-w64-ucrt-x86_64-gcc
    pause & exit /b 1
)

where nasm >nul 2>&1
if errorlevel 1 (
    echo.
    echo [ERROR] nasm tidak ditemukan!
    echo Buka MSYS2 UCRT64 lalu jalankan:
    echo   pacman -S nasm
    pause & exit /b 1
)

where ld >nul 2>&1
if errorlevel 1 (
    echo.
    echo [ERROR] ld (linker) tidak ditemukan!
    pause & exit /b 1
)

echo [OK] gcc  : ditemukan
echo [OK] nasm : ditemukan
echo [OK] ld   : ditemukan
echo.

:: ── BUAT FOLDER OUTPUT ──────────────────────────
if not exist "build" mkdir build

:: ── 1. BOOTLOADER ───────────────────────────────
echo [1/5] Kompilasi Bootloader (ASM)...
nasm -f bin boot/boot.asm -o build/boot.bin
if errorlevel 1 (
    echo.
    echo [GAGAL] Error di boot.asm!
    echo Cek baris yang error di atas.
    pause & exit /b 1
)
echo [OK]  build/boot.bin ^(bootloader siap^)

:: ── 2. COMPILE KERNEL C ─────────────────────────
echo.
echo [2/5] Kompilasi Kernel C...

set GCC_FLAGS=-m32 -ffreestanding -fno-builtin ^
    -fno-stack-protector -nostdlib -nostdinc ^
    -Wall -I kernel

gcc %GCC_FLAGS% -c kernel/kernel.c   -o build/kernel.o
if errorlevel 1 ( echo [GAGAL] kernel.c & pause & exit /b 1 )
echo [OK]  kernel.o

gcc %GCC_FLAGS% -c kernel/vga.c      -o build/vga.o
if errorlevel 1 ( echo [GAGAL] vga.c & pause & exit /b 1 )
echo [OK]  vga.o

gcc %GCC_FLAGS% -c kernel/keyboard.c -o build/keyboard.o
if errorlevel 1 ( echo [GAGAL] keyboard.c & pause & exit /b 1 )
echo [OK]  keyboard.o

gcc %GCC_FLAGS% -c kernel/shell.c    -o build/shell.o
if errorlevel 1 ( echo [GAGAL] shell.c & pause & exit /b 1 )
echo [OK]  shell.o

:: ── 3. LINKING ──────────────────────────────────
echo.
echo [3/5] Linking semua jadi kernel.bin...
ld -m i386pe -T linker.ld --oformat binary ^
    -o build/kernel.bin ^
    build/kernel.o build/vga.o build/keyboard.o build/shell.o
if errorlevel 1 (
    echo [GAGAL] Linking error!
    echo Kemungkinan: simbol tidak ditemukan atau linker.ld salah
    pause & exit /b 1
)
echo [OK]  build/kernel.bin

:: ── 4. BUAT DISK IMAGE ──────────────────────────
echo.
echo [4/5] Membuat NusantaraOS.img...
copy /b build\boot.bin + build\kernel.bin NusantaraOS.img >nul
if errorlevel 1 (
    echo [GAGAL] Gagal buat disk image!
    pause & exit /b 1
)

:: Tampilkan ukuran file
for %%I in (NusantaraOS.img) do (
    echo [OK]  NusantaraOS.img ^(%%~zI bytes^)
)

:: ── 5. JALANKAN QEMU ────────────────────────────
echo.
echo [5/5] Menjalankan di QEMU...
echo.
echo ════════════════════════════════════════
echo   Ctrl+Alt+G  = lepas mouse dari QEMU
echo   Ctrl+Alt+2  = masuk QEMU monitor
echo   Ctrl+Alt+1  = kembali ke layar OS
echo   Tutup window = matikan QEMU
echo ════════════════════════════════════════
echo.

qemu-system-x86_64 ^
    -drive format=raw,file=NusantaraOS.img ^
    -m 512M ^
    -name "NusantaraOS v1.0" ^
    -monitor stdio

echo.
echo [SELESAI] QEMU ditutup.
pause