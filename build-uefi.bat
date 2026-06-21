@echo off
setlocal

echo ================================================
echo   NusantaraOS - UEFI BUILD SYSTEM
echo ================================================

set MSYS2=C:\msys64\ucrt64\bin
set MSYS2USR=C:\msys64\usr\bin
set PATH=%MSYS2%;%MSYS2USR%;%PATH%

echo [CHECK] Tools...
where x86_64-w64-mingw32-gcc >nul 2>&1
if errorlevel 1 (
    echo [ERROR] x86_64-w64-mingw32-gcc tidak ditemukan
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

echo [OK] UEFI tools ready
echo.

if not exist build mkdir build
if not exist build\uefi mkdir build\uefi
if not exist build\uefi\EFI mkdir build\uefi\EFI
if not exist build\uefi\EFI\BOOT mkdir build\uefi\EFI\BOOT
if not exist build\uefi\NUSANTARA mkdir build\uefi\NUSANTARA

echo [1/4] Compile KERNEL64.BIN...
set KFLAGS=-ffreestanding -fno-stack-protector -mno-red-zone -mgeneral-regs-only -fno-asynchronous-unwind-tables -fno-unwind-tables -Wall -Wextra -nostdlib -I kernel64

x86_64-w64-mingw32-gcc ^
    %KFLAGS% ^
    -c kernel64\kernel64.c ^
    -o build\kernel64.o

if errorlevel 1 (
    echo [ERROR] kernel64.c gagal dikompilasi
    exit /b 1
)

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\console.c -o build\kernel64-console.o
if errorlevel 1 ( echo [ERROR] console.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\keyboard.c -o build\kernel64-keyboard.o
if errorlevel 1 ( echo [ERROR] keyboard.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\apps.c -o build\kernel64-apps.o
if errorlevel 1 ( echo [ERROR] apps.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\interrupts.c -o build\kernel64-interrupts.o
if errorlevel 1 ( echo [ERROR] interrupts.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\memory.c -o build\kernel64-memory.o
if errorlevel 1 ( echo [ERROR] memory.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\heap.c -o build\kernel64-heap.o
if errorlevel 1 ( echo [ERROR] heap.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\shell.c -o build\kernel64-shell.o
if errorlevel 1 ( echo [ERROR] shell.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\timer.c -o build\kernel64-timer.o
if errorlevel 1 ( echo [ERROR] timer.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\paging.c -o build\kernel64-paging.o
if errorlevel 1 ( echo [ERROR] paging.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\gdt.c -o build\kernel64-gdt.o
if errorlevel 1 ( echo [ERROR] gdt.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\tss.c -o build\kernel64-tss.o
if errorlevel 1 ( echo [ERROR] tss.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\task.c -o build\kernel64-task.o
if errorlevel 1 ( echo [ERROR] task.c gagal dikompilasi & exit /b 1 )

x86_64-w64-mingw32-gcc %KFLAGS% -c kernel64\syscall.c -o build\kernel64-syscall.o
if errorlevel 1 ( echo [ERROR] syscall.c gagal dikompilasi & exit /b 1 )

ld -m i386pep --image-base 0 -T kernel64\linker.ld -o build\kernel64.pe ^
    build\kernel64.o ^
    build\kernel64-console.o ^
    build\kernel64-keyboard.o ^
    build\kernel64-apps.o ^
    build\kernel64-interrupts.o ^
    build\kernel64-memory.o ^
    build\kernel64-heap.o ^
    build\kernel64-shell.o ^
    build\kernel64-timer.o ^
    build\kernel64-paging.o ^
    build\kernel64-gdt.o ^
    build\kernel64-tss.o ^
    build\kernel64-task.o ^
    build\kernel64-syscall.o
if errorlevel 1 (
    echo [ERROR] kernel64 link gagal
    exit /b 1
)

objcopy -O binary build\kernel64.pe build\uefi\NUSANTARA\KERNEL64.BIN
if errorlevel 1 (
    echo [ERROR] KERNEL64.BIN gagal dibuat
    exit /b 1
)
echo [OK] build\uefi\NUSANTARA\KERNEL64.BIN
echo.

echo [2/4] Compile BOOTX64-SHELL.EFI fallback...
x86_64-w64-mingw32-gcc ^
    -ffreestanding ^
    -fno-stack-protector ^
    -fshort-wchar ^
    -mno-red-zone ^
    -Wall -Wextra ^
    -nostdlib ^
    -Wl,--subsystem,10 ^
    -Wl,--entry,efi_main ^
    uefi\bootx64.c ^
    -o build\uefi\EFI\BOOT\BOOTX64-SHELL.EFI

if errorlevel 1 (
    echo [ERROR] BOOTX64-SHELL.EFI gagal dibuat
    exit /b 1
)
echo [OK] build\uefi\EFI\BOOT\BOOTX64-SHELL.EFI
echo.

echo [3/4] Compile BOOTX64.EFI loader...
x86_64-w64-mingw32-gcc ^
    -ffreestanding ^
    -fno-stack-protector ^
    -fshort-wchar ^
    -mno-red-zone ^
    -Wall -Wextra ^
    -nostdlib ^
    -Wl,--subsystem,10 ^
    -Wl,--entry,efi_main ^
    uefi\loaderx64.c ^
    -o build\uefi\EFI\BOOT\BOOTX64.EFI

if errorlevel 1 (
    echo [ERROR] BOOTX64.EFI loader gagal dibuat
    exit /b 1
)
echo [OK] build\uefi\EFI\BOOT\BOOTX64.EFI
echo.

echo \EFI\BOOT\BOOTX64.EFI > build\uefi\startup.nsh
echo [OK] build\uefi\startup.nsh
echo.

echo [4/4] USB layout ready:
echo     build\uefi\EFI\BOOT\BOOTX64.EFI
echo     build\uefi\EFI\BOOT\BOOTX64-SHELL.EFI
echo     build\uefi\NUSANTARA\KERNEL64.BIN
echo     build\uefi\startup.nsh
echo.
echo Cara pakai:
echo   1. Format flashdisk sebagai FAT32.
echo   2. Copy folder build\uefi\EFI dan build\uefi\NUSANTARA ke root flashdisk.
echo   3. Copy build\uefi\startup.nsh ke root flashdisk untuk fallback UEFI Shell.
echo   4. Boot dari menu UEFI laptop.
echo.
echo [DONE]
exit /b 0
