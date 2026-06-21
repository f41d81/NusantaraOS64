#ifndef NUSANTARA64_TYPES_H
#define NUSANTARA64_TYPES_H

typedef unsigned long long u64;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

typedef struct {
    void* framebuffer_base;
    u32 width;
    u32 height;
    u32 pixels_per_scanline;
    u32 pixel_format;
    void* memory_map;
    u64 memory_map_size;
    u64 memory_map_descriptor_size;
} BootInfo;

#endif
