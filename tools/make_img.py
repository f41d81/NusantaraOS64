#!/usr/bin/env python3
"""
Buat FAT32 disk image untuk NusantaraOS UEFI
Tidak perlu tools tambahan - pakai struct Python murni
"""
import struct, os, shutil, math

# ── Konfigurasi ────────────────────────────────────────
IMG_SIZE_MB  = 64
SECTOR_SIZE  = 512
CLUSTER_SIZE = 4096  # 8 sektor per cluster
IMG_PATH     = "tools/uefi_disk.img"
EFI_FILE     = "build/uefi/EFI/BOOT/BOOTX64.EFI"

print("=" * 45)
print("  NusantaraOS - FAT32 Image Builder")
print("=" * 45)

# ── Baca file EFI ──────────────────────────────────────
if not os.path.exists(EFI_FILE):
    print(f"[ERROR] File tidak ditemukan: {EFI_FILE}")
    exit(1)

with open(EFI_FILE, "rb") as f:
    efi_data = f.read()
print(f"[OK] BOOTX64.EFI = {len(efi_data):,} bytes")

# ── Hitung geometri FAT32 ──────────────────────────────
total_sectors    = (IMG_SIZE_MB * 1024 * 1024) // SECTOR_SIZE
sectors_per_clus = CLUSTER_SIZE // SECTOR_SIZE
reserved_sectors = 32
num_fats         = 2
root_cluster     = 2

# Hitung ukuran FAT
data_sectors = total_sectors - reserved_sectors
fat_size = math.ceil((data_sectors // sectors_per_clus + 2) * 4 / SECTOR_SIZE)
fat_size = max(fat_size, 1)

data_start = reserved_sectors + (num_fats * fat_size)

print(f"[OK] Total sectors  = {total_sectors:,}")
print(f"[OK] FAT size       = {fat_size} sectors")
print(f"[OK] Data start     = sector {data_start}")

# ── Buat image kosong ─────────────────────────────────
img = bytearray(IMG_SIZE_MB * 1024 * 1024)

# ── FAT32 Boot Sector (VBR) ───────────────────────────
vbr = bytearray(SECTOR_SIZE)

# Jump boot + NOP
vbr[0:3]   = b'\xEB\x58\x90'
# OEM Name
vbr[3:11]  = b'MSWIN4.1'
# Bytes per sector
struct.pack_into('<H', vbr, 11, SECTOR_SIZE)
# Sectors per cluster
vbr[13]    = sectors_per_clus
# Reserved sectors
struct.pack_into('<H', vbr, 14, reserved_sectors)
# Number of FATs
vbr[16]    = num_fats
# Root entry count (0 for FAT32)
struct.pack_into('<H', vbr, 17, 0)
# Total sectors 16 (0 = use 32-bit field)
struct.pack_into('<H', vbr, 19, 0)
# Media type
vbr[21]    = 0xF8
# FAT size 16 (0 for FAT32)
struct.pack_into('<H', vbr, 22, 0)
# Sectors per track
struct.pack_into('<H', vbr, 24, 63)
# Number of heads
struct.pack_into('<H', vbr, 26, 255)
# Hidden sectors
struct.pack_into('<I', vbr, 28, 0)
# Total sectors 32
struct.pack_into('<I', vbr, 32, total_sectors)
# FAT size 32
struct.pack_into('<I', vbr, 36, fat_size)
# Flags
struct.pack_into('<H', vbr, 40, 0)
# Version
struct.pack_into('<H', vbr, 42, 0)
# Root cluster
struct.pack_into('<I', vbr, 44, root_cluster)
# FSInfo sector
struct.pack_into('<H', vbr, 48, 1)
# Backup boot sector
struct.pack_into('<H', vbr, 50, 6)
# Drive number
vbr[64]    = 0x80
# Boot signature
vbr[66]    = 0x29
# Volume ID
struct.pack_into('<I', vbr, 67, 0x4E555331)  # NUS1
# Volume label
vbr[71:82] = b'NUSANTARAOS'
# File system type
vbr[82:90] = b'FAT32   '
# Boot sector signature
struct.pack_into('<H', vbr, 510, 0xAA55)

img[0:SECTOR_SIZE] = vbr
print("[OK] Boot sector dibuat")

# ── FAT Tables ────────────────────────────────────────
def write_fat(img, fat_offset, chains):
    """Tulis FAT table ke image"""
    # Entry 0: media type
    struct.pack_into('<I', img, fat_offset, 0x0FFFFFF8)
    # Entry 1: end of chain
    struct.pack_into('<I', img, fat_offset + 4, 0x0FFFFFFF)
    for clus, next_clus in chains.items():
        offset = fat_offset + clus * 4
        struct.pack_into('<I', img, offset, next_clus)

def cluster_to_sector(clus):
    return data_start + (clus - 2) * sectors_per_clus

def cluster_to_offset(clus):
    return cluster_to_sector(clus) * SECTOR_SIZE

# ── Hitung cluster yang dibutuhkan ─────────────────────
# Cluster layout:
# 2 = root directory
# 3 = direktori EFI
# 4 = direktori EFI/BOOT
# 5,6,... = file BOOTX64.EFI

clus_root     = 2
clus_efi_dir  = 3
clus_boot_dir = 4
clus_efi_file_start = 5

# Hitung berapa cluster untuk file EFI
bytes_per_cluster = sectors_per_clus * SECTOR_SIZE
efi_clusters = math.ceil(len(efi_data) / bytes_per_cluster)
print(f"[OK] EFI butuh {efi_clusters} cluster")

# ── Buat FAT chain ────────────────────────────────────
fat_chains = {}
fat_chains[clus_root]     = 0x0FFFFFFF  # root dir = 1 cluster
fat_chains[clus_efi_dir]  = 0x0FFFFFFF  # EFI dir = 1 cluster
fat_chains[clus_boot_dir] = 0x0FFFFFFF  # BOOT dir = 1 cluster

# Chain untuk file EFI
for i in range(efi_clusters):
    clus = clus_efi_file_start + i
    if i < efi_clusters - 1:
        fat_chains[clus] = clus + 1  # next cluster
    else:
        fat_chains[clus] = 0x0FFFFFFF  # end of chain

# Tulis FAT1 dan FAT2
fat1_offset = reserved_sectors * SECTOR_SIZE
fat2_offset = fat1_offset + fat_size * SECTOR_SIZE
write_fat(img, fat1_offset, fat_chains)
write_fat(img, fat2_offset, fat_chains)
print("[OK] FAT table dibuat")

# ── Helper buat directory entry ───────────────────────
def make_dir_entry(name_8_3, attr, cluster, size):
    """Buat 32-byte FAT directory entry"""
    entry = bytearray(32)
    # Nama 8.3
    name_bytes = name_8_3.encode('ascii').ljust(11)[:11]
    entry[0:11] = name_bytes
    # Attribute: 0x10=dir, 0x20=archive
    entry[11] = attr
    # Cluster high
    struct.pack_into('<H', entry, 20, (cluster >> 16) & 0xFFFF)
    # Cluster low
    struct.pack_into('<H', entry, 26, cluster & 0xFFFF)
    # File size
    struct.pack_into('<I', entry, 28, size)
    return entry

def make_dot_entries(self_clus, parent_clus):
    """Buat entry . dan .. untuk direktori"""
    dot    = make_dir_entry('.          ', 0x10, self_clus,   0)
    dotdot = make_dir_entry('..         ', 0x10, parent_clus, 0)
    return dot + dotdot

# ── Root Directory ────────────────────────────────────
root_offset = cluster_to_offset(clus_root)

# Entry untuk folder EFI
efi_dir_entry = make_dir_entry('EFI        ', 0x10, clus_efi_dir, 0)
img[root_offset:root_offset+32] = efi_dir_entry
print("[OK] Root dir dibuat (EFI/)")

# ── Direktori EFI ─────────────────────────────────────
efi_offset = cluster_to_offset(clus_efi_dir)

# . dan ..
img[efi_offset:efi_offset+64] = make_dot_entries(clus_efi_dir, clus_root)
# Entry untuk BOOT
boot_entry = make_dir_entry('BOOT       ', 0x10, clus_boot_dir, 0)
img[efi_offset+64:efi_offset+96] = boot_entry
print("[OK] EFI/ dir dibuat (BOOT/)")

# ── Direktori EFI/BOOT ────────────────────────────────
boot_offset = cluster_to_offset(clus_boot_dir)

# . dan ..
img[boot_offset:boot_offset+64] = make_dot_entries(clus_boot_dir, clus_efi_dir)
# Entry untuk BOOTX64.EFI
efi_file_entry = make_dir_entry('BOOTX64 EFI', 0x20,
                                 clus_efi_file_start, len(efi_data))
img[boot_offset+64:boot_offset+96] = efi_file_entry
print("[OK] EFI/BOOT/ dir dibuat (BOOTX64.EFI)")

# ── Tulis data file EFI ───────────────────────────────
file_offset = cluster_to_offset(clus_efi_file_start)
img[file_offset:file_offset+len(efi_data)] = efi_data
print(f"[OK] BOOTX64.EFI ditulis ke cluster {clus_efi_file_start}")

# ── Simpan image ──────────────────────────────────────
with open(IMG_PATH, 'wb') as f:
    f.write(img)

size_mb = os.path.getsize(IMG_PATH) / (1024*1024)
print()
print("=" * 45)
print(f"[DONE] {IMG_PATH} ({size_mb:.0f} MB)")
print("  Struktur:")
print("  /EFI/BOOT/BOOTX64.EFI ✓")
print("=" * 45)
