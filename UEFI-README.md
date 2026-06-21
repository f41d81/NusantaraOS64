# NusantaraOS UEFI Boot

Target UEFI utama memakai file standar:

```text
EFI/BOOT/BOOTX64.EFI
```

`BOOTX64.EFI` sekarang bertindak sebagai loader. Loader membaca kernel mandiri:

```text
NUSANTARA/KERNEL64.BIN
```

Setelah kernel dimuat, tampilan utama adalah:

```text
NUSANTARAOS64
Ventoy-style boot menu
```

Tampilan kernel64 sekarang memakai menu navigasi ala Ventoy:

- `typing`
- `notes`
- `sysinfo`
- `keytest`
- `halo`
- `bantuan`
- `reboot`
- `halt`

Kernel64 sekarang juga membawa fondasi awal yang lebih kuat:

- IDT dan handler exception untuk diagnostik fault di layar.
- Pembacaan ringkas `memory map` UEFI agar kernel tahu RAM usable.
- Heap kernel sederhana agar struktur data dinamis mulai bisa dipakai.
- Console framebuffer, PS/2 keyboard polling, dan utility apps tetap aktif.

Command kernel64 saat ini:

```text
bantuan
bersih
halo
sysinfo
keytest
typing
notes
halt
reboot
```

Shell UEFI lama tetap tersedia sebagai fallback/debug:

```text
EFI/BOOT/BOOTX64-SHELL.EFI
```

Cara build:

```bat
cd D:\ProjectOS\NusantaraOS
build-uefi.bat
```

Cara pasang ke flashdisk:

1. Format flashdisk sebagai FAT32.
2. Copy folder `build\uefi\EFI` dan `build\uefi\NUSANTARA` ke root flashdisk.
3. Copy `build\uefi\startup.nsh` ke root flashdisk jika ingin fallback UEFI Shell/QEMU otomatis.
4. Struktur akhir flashdisk harus menjadi:

```text
E:\
├── EFI
│   └── BOOT
│       ├── BOOTX64.EFI
│       └── BOOTX64-SHELL.EFI
├── NUSANTARA
│   └── KERNEL64.BIN
└── startup.nsh
```

Boot lewat menu UEFI laptop. Target ini terpisah dari `NusantaraOS.img`
legacy BIOS agar jalur boot lama tetap aman.

Jika ingin menjalankan shell UEFI aplikasi lama dari UEFI Shell:

```text
FS0:\EFI\BOOT\BOOTX64-SHELL.EFI
```

Gunakan fallback ini jika keyboard PS/2 kernel64 belum terbaca di laptop
tertentu. Fallback masih memakai UEFI Simple Text Input/Output.
