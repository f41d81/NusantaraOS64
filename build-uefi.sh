#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$ROOT_DIR/build"
UEFI_DIR="$BUILD_DIR/uefi"
OBJ_DIR="$BUILD_DIR/obj"
KERNEL64_DIR="$ROOT_DIR/kernel64"
UEFI_DIR_SRC="$ROOT_DIR/uefi"

CC="${CC:-x86_64-w64-mingw32-gcc}"
LD="${LD:-ld}"
OBJCOPY="${OBJCOPY:-objcopy}"

mkdir -p "$BUILD_DIR" "$UEFI_DIR" "$UEFI_DIR/EFI/BOOT" "$UEFI_DIR/NUSANTARA" "$OBJ_DIR"

if ! command -v "$CC" >/dev/null 2>&1; then
  echo "[ERROR] Required compiler not found: $CC" >&2
  echo "Install x86_64-w64-mingw32-gcc or set CC to a compatible cross-compiler." >&2
  exit 1
fi

if ! command -v "$LD" >/dev/null 2>&1; then
  echo "[ERROR] Required linker not found: $LD" >&2
  exit 1
fi

if ! command -v "$OBJCOPY" >/dev/null 2>&1; then
  echo "[ERROR] Required objcopy tool not found: $OBJCOPY" >&2
  exit 1
fi

KFLAGS=(-ffreestanding -fno-stack-protector -mno-red-zone -mgeneral-regs-only -fno-asynchronous-unwind-tables -fno-unwind-tables -Wall -Wextra -nostdlib -I "$KERNEL64_DIR")

compile_kernel() {
  local src="$1"
  local out="$2"
  echo "[CC] $src"
  "$CC" "${KFLAGS[@]}" -c "$src" -o "$out"
}

compile_uefi() {
  local src="$1"
  local out="$2"
  echo "[CC] $src"
  "$CC" -ffreestanding -fno-stack-protector -fshort-wchar -mno-red-zone -Wall -Wextra -nostdlib -Wl,--subsystem,10 -Wl,--entry,efi_main "$src" -o "$out"
}

compile_kernel "$KERNEL64_DIR/kernel64.c" "$OBJ_DIR/kernel64.o"
compile_kernel "$KERNEL64_DIR/console.c" "$OBJ_DIR/kernel64-console.o"
compile_kernel "$KERNEL64_DIR/keyboard.c" "$OBJ_DIR/kernel64-keyboard.o"
compile_kernel "$KERNEL64_DIR/apps.c" "$OBJ_DIR/kernel64-apps.o"
compile_kernel "$KERNEL64_DIR/interrupts.c" "$OBJ_DIR/kernel64-interrupts.o"
compile_kernel "$KERNEL64_DIR/memory.c" "$OBJ_DIR/kernel64-memory.o"
compile_kernel "$KERNEL64_DIR/heap.c" "$OBJ_DIR/kernel64-heap.o"
compile_kernel "$KERNEL64_DIR/shell.c" "$OBJ_DIR/kernel64-shell.o"
compile_kernel "$KERNEL64_DIR/timer.c" "$OBJ_DIR/kernel64-timer.o"
compile_kernel "$KERNEL64_DIR/paging.c" "$OBJ_DIR/kernel64-paging.o"
compile_kernel "$KERNEL64_DIR/gdt.c" "$OBJ_DIR/kernel64-gdt.o"
compile_kernel "$KERNEL64_DIR/tss.c" "$OBJ_DIR/kernel64-tss.o"
compile_kernel "$KERNEL64_DIR/task.c" "$OBJ_DIR/kernel64-task.o"
compile_kernel "$KERNEL64_DIR/syscall.c" "$OBJ_DIR/kernel64-syscall.o"

echo "[LD] kernel64.pe"
"$LD" -m i386pep --image-base 0 -T "$ROOT_DIR/linker.ld" -o "$BUILD_DIR/kernel64.pe" \
  "$OBJ_DIR/kernel64.o" \
  "$OBJ_DIR/kernel64-console.o" \
  "$OBJ_DIR/kernel64-keyboard.o" \
  "$OBJ_DIR/kernel64-apps.o" \
  "$OBJ_DIR/kernel64-interrupts.o" \
  "$OBJ_DIR/kernel64-memory.o" \
  "$OBJ_DIR/kernel64-heap.o" \
  "$OBJ_DIR/kernel64-shell.o" \
  "$OBJ_DIR/kernel64-timer.o" \
  "$OBJ_DIR/kernel64-paging.o" \
  "$OBJ_DIR/kernel64-gdt.o" \
  "$OBJ_DIR/kernel64-tss.o" \
  "$OBJ_DIR/kernel64-task.o" \
  "$OBJ_DIR/kernel64-syscall.o"

echo "[OBJCOPY] KERNEL64.BIN"
"$OBJCOPY" -O binary "$BUILD_DIR/kernel64.pe" "$UEFI_DIR/NUSANTARA/KERNEL64.BIN"

compile_uefi "$UEFI_DIR_SRC/bootx64.c" "$UEFI_DIR/EFI/BOOT/BOOTX64-SHELL.EFI"
compile_uefi "$UEFI_DIR_SRC/loaderx64.c" "$UEFI_DIR/EFI/BOOT/BOOTX64.EFI"

echo '\EFI\BOOT\BOOTX64.EFI' > "$UEFI_DIR/startup.nsh"

echo "Build completed successfully."
echo "Outputs:"
echo "  $UEFI_DIR/NUSANTARA/KERNEL64.BIN"
echo "  $UEFI_DIR/EFI/BOOT/BOOTX64.EFI"
echo "  $UEFI_DIR/EFI/BOOT/BOOTX64-SHELL.EFI"
