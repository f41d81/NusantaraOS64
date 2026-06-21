; ============================================================
; NusantaraOS — Bootloader v1.0
; Tugas: 
;   1. Tampilkan pesan boot
;   2. Pindah dari Real Mode (16-bit) ke Protected Mode (32-bit)
;   3. Load dan jalankan kernel
; ============================================================

[BITS 16]           ; CPU mulai dalam mode 16-bit
[ORG 0x7C00]        ; BIOS load kita ke alamat ini

; ── ENTRY POINT ─────────────────────────────────────────────
start:
    cli                 ; Matikan interrupt sementara
    mov [boot_drive], dl ; Simpan drive boot dari BIOS (HDD/USB)
    xor ax, ax          ; AX = 0 (cara cepat set ke nol)
    mov ds, ax          ; Data segment = 0
    mov es, ax          ; Extra segment = 0
    mov ss, ax          ; Stack segment = 0
    mov sp, 0x7C00      ; Stack mulai di bawah bootloader
    sti                 ; Nyalakan interrupt kembali

    ; Tampilkan pesan loading
    mov si, msg_boot
    call print16

    ; ── LOAD KERNEL DARI DISK ──────────────────────────────
    ; Kernel kita simpan di sektor 2 dst di disk
    mov ah, 0x02        ; BIOS function: baca sektor
    mov al, 32          ; Baca 32 sektor (16KB, cukup untuk kernel kita)
    mov ch, 0           ; Cylinder 0
    mov cl, 2           ; Mulai dari sektor 2 (sektor 1 = bootloader)
    mov dh, 0           ; Head 0
    mov dl, [boot_drive]; Drive yang benar-benar dipakai BIOS untuk boot
    mov bx, 0x1000      ; Muat ke alamat memori 0x1000
    mov es, bx
    mov bx, 0x0000
    int 0x13            ; Panggil BIOS disk interrupt

    jc disk_error       ; Kalau error, lompat ke handler

    ; Setelah BIOS selesai dipakai, matikan interrupt hardware.
    ; Kernel saat ini belum punya IDT/IRQ handler. Jika timer/keyboard IRQ
    ; masuk di protected mode, CPU bisa triple fault dan QEMU terlihat reboot.
    cli

    ; ── AKTIFKAN A20 LINE ──────────────────────────────────
    ; Supaya bisa akses memori lebih dari 1MB
    in al, 0x92
    or al, 2
    out 0x92, al

    ; ── SETUP GDT (Global Descriptor Table) ────────────────
    ; GDT = "peta izin akses memori" untuk Protected Mode
    lgdt [gdt_descriptor]

    ; ── MASUK KE PROTECTED MODE (32-BIT) ───────────────────
    mov eax, cr0
    or eax, 1           ; Set bit PE (Protection Enable)
    mov cr0, eax

    ; Lompat jauh ke code segment 32-bit
    jmp 0x08:protected_mode_start

; ── PRINT FUNCTION (Real Mode) ──────────────────────────────
print16:
    mov ah, 0x0E
.loop:
    lodsb
    cmp al, 0
    je .done
    int 0x10
    jmp .loop
.done:
    ret

; ── ERROR HANDLER ────────────────────────────────────────────
disk_error:
    mov si, msg_error
    call print16
    jmp $               ; Berhenti di sini

; ── DATA ─────────────────────────────────────────────────────
msg_boot  db 'NusantaraOS Loading...', 13, 10, 0
msg_error db '[ERROR] Gagal baca disk!', 13, 10, 0
boot_drive db 0

; ── GDT (Global Descriptor Table) ───────────────────────────
; Ini "tiket izin" CPU untuk akses memori di Protected Mode
gdt_start:
    ; Null descriptor (wajib ada, isinya nol semua)
    dq 0

    ; Code segment — CPU boleh baca & eksekusi
    dw 0xFFFF           ; Limit bawah
    dw 0x0000           ; Base bawah
    db 0x00             ; Base tengah
    db 10011010b        ; Access: present, ring0, code, readable
    db 11001111b        ; Flags: 32-bit, 4KB granularity
    db 0x00             ; Base atas

    ; Data segment — CPU boleh baca & tulis
    dw 0xFFFF
    dw 0x0000
    db 0x00
    db 10010010b        ; Access: present, ring0, data, writable
    db 11001111b
    db 0x00

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; Ukuran GDT
    dd gdt_start                 ; Alamat GDT

; ── PROTECTED MODE CODE (32-BIT) ────────────────────────────
[BITS 32]
protected_mode_start:
    ; Setup segment registers untuk 32-bit
    mov ax, 0x10        ; Data segment selector (entry ke-2 di GDT)
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov esp, 0x90000    ; Stack baru di memori atas

    ; Lompat ke kernel!
    jmp 0x08:0x10000    ; Kernel dimuat di 0x10000

; ── MBR PARTITION TABLE & SIGNATURE ──────────────────────────
times 446-($-$$) db 0

; Entry partisi aktif agar beberapa BIOS mengenali USB sebagai bootable.
; Partisi dimulai di LBA 1, tepat setelah MBR. Isinya kernel raw, bukan FAT/NTFS.
db 0x80                 ; bootable
db 0x00, 0x02, 0x00     ; start CHS: C0/H0/S2
db 0xDA                 ; non-filesystem data
db 0xFE, 0xFF, 0xFF     ; end CHS dummy
dd 1                    ; start LBA
dd 2879                 ; sisa sektor pada image 1.44MB

times 510-($-$$) db 0
dw 0xAA55               ; Tanda tangan wajib bootloader
