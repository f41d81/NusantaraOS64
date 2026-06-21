@echo off
setlocal

echo ================================================
echo   NusantaraOS - BUILD SYSTEM
echo ================================================

set MSYS2=C:\msys64\ucrt64\bin
set MSYS2USR=C:\msys64\usr\bin
set PATH=%MSYS2%;%MSYS2USR%;%PATH%

echo [CHECK] Tools...
where gcc >nul 2>&1
if errorlevel 1 (
    echo [ERROR] gcc tidak ditemukan
    exit /b 1
)

where nasm >nul 2>&1
if errorlevel 1 (
    echo [ERROR] nasm tidak ditemukan
    exit /b 1
)

where ld >nul 2>&1
if errorlevel 1 (
    echo [ERROR] ld tidak ditemukan
    exit /b 1
)

where objcopy >nul 2>&1
if errorlevel 1 (
    echo [ERROR] objcopy tidak ditemukan
    exit /b 1
)

echo [OK] Tools ready
echo.

if not exist build mkdir build

echo [1/4] Bootloader ASM...
nasm -f bin boot\boot.asm -o build\boot.bin
if errorlevel 1 (
    echo [ERROR] bootloader failed
    exit /b 1
)
echo [OK] boot.bin created
echo.

echo [2/4] Compile kernel objects...
set FLAGS=-m32 -ffreestanding -fno-builtin -fno-stack-protector -nostdlib -nostdinc -Wall -I kernel

gcc %FLAGS% -c kernel\kernel.c -o build\kernel.o
if errorlevel 1 ( echo [ERROR] kernel.c & exit /b 1 )
echo [OK] kernel.o

gcc %FLAGS% -c kernel\vga.c -o build\vga.o
if errorlevel 1 ( echo [ERROR] vga.c & exit /b 1 )
echo [OK] vga.o

gcc %FLAGS% -c kernel\keyboard.c -o build\keyboard.o
if errorlevel 1 ( echo [ERROR] keyboard.c & exit /b 1 )
echo [OK] keyboard.o

gcc %FLAGS% -c kernel\shell.c -o build\shell.o
if errorlevel 1 ( echo [ERROR] shell.c & exit /b 1 )
echo [OK] shell.o

gcc %FLAGS% -c kernel\app.c -o build\app.o
if errorlevel 1 ( echo [ERROR] app.c & exit /b 1 )
echo [OK] app.o
echo.

echo [3/4] Linking kernel...
ld -m i386pe --image-base 0 -T linker.ld -o build\kernel.pe build\kernel.o build\vga.o build\keyboard.o build\shell.o build\app.o
if errorlevel 1 (
    echo [ERROR] linker failed
    exit /b 1
)
echo [OK] kernel.pe created

objcopy -O binary build\kernel.pe build\kernel.bin
if errorlevel 1 (
    echo [ERROR] objcopy failed
    exit /b 1
)
echo [OK] kernel.bin created
echo.

echo [4/4] Creating disk image...
copy /Y /B build\boot.bin+build\kernel.bin NusantaraOS.img
if errorlevel 1 (
    echo [ERROR] image creation failed
    exit /b 1
)
echo [OK] NusantaraOS.img created

fsutil file seteof NusantaraOS.img 1474560 >nul
if errorlevel 1 (
    echo [ERROR] gagal membuat ukuran image 1.44MB
    exit /b 1
)
echo [OK] Image padded to 1.44MB

if /I "%~1"=="--no-run" goto done

echo.
echo [RUN] Starting QEMU...
where qemu-system-x86_64 >nul 2>&1
if errorlevel 1 (
    echo [ERROR] qemu-system-x86_64 tidak ditemukan di PATH
    echo         Build berhasil. Jalankan dengan: build.bat --no-run
    exit /b 1
)

qemu-system-x86_64 -drive format=raw,file=NusantaraOS.img -m 512M -serial stdio -no-reboot -name "NusantaraOS v1.0"
if errorlevel 1 (
    echo [ERROR] QEMU gagal dijalankan
    exit /b 1
)

:done
echo.
echo [DONE]
exit /b 0
