#include "console.h"

static BootInfo *boot;
static u32 cursor_x = 24;
static u32 cursor_y = 24;
static u32 fg = 0x00E8E8E8;
static u32 bg = 0x00000000;
static const u32 char_w = 14;
static const u32 line_h = 30;

static void put_pixel(u32 x, u32 y, u32 color)
{
    u32 *fb;
    if (!boot || !boot->framebuffer_base)
        return;
    if (x >= boot->width || y >= boot->height)
        return;
    fb = (u32 *)boot->framebuffer_base;
    fb[y * boot->pixels_per_scanline + x] = color;
}

static inline void outb(u16 port, u8 value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline u8 inb(u16 port)
{
    u8 value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_init(void)
{
    // Configure COM1 (0x3F8) for 8N1, 115200 baud.
    outb(0x3F8 + 1, 0x00);
    outb(0x3F8 + 3, 0x80);
    outb(0x3F8 + 0, 0x03);
    outb(0x3F8 + 1, 0x00);
    outb(0x3F8 + 3, 0x03);
    outb(0x3F8 + 2, 0xC7);
    outb(0x3F8 + 4, 0x0B);
}

static int serial_is_transmit_empty(void)
{
    return inb(0x3F8 + 5) & 0x20;
}

static void serial_write_char(char c)
{
    while (!serial_is_transmit_empty())
        ;
    outb(0x3F8, (u8)c);
}

// Write a NUL-terminated string directly to serial (no framebuffer ops)
void serial_write_string_raw(const char *s)
{
    while (s && *s)
    {
        serial_write_char(*s++);
    }
}

// Write a hex value directly to serial (prefix 0x)
void serial_write_hex_raw(u64 value)
{
    const char *digits = "0123456789ABCDEF";
    serial_write_string_raw("0x");
    int started = 0;
    for (int shift = 60; shift >= 0; shift -= 4)
    {
        u8 d = (u8)((value >> shift) & 0xF);
        if (d != 0 || started || shift == 0)
        {
            started = 1;
            serial_write_char(digits[d]);
        }
    }
}

static void fill_rect(u32 x, u32 y, u32 w, u32 h, u32 color)
{
    u32 yy;
    u32 xx;
    for (yy = 0; yy < h; yy++)
    {
        for (xx = 0; xx < w; xx++)
        {
            put_pixel(x + xx, y + yy, color);
        }
    }
}

static const char *glyph(char c)
{
    if (c >= 'a' && c <= 'z')
        c = (char)(c - 32);
    switch (c)
    {
    case '0':
        return "111101101101101101111";
    case '1':
        return "010110010010010010111";
    case '2':
        return "111001001111100100111";
    case '3':
        return "111001001111001001111";
    case '4':
        return "101101101111001001001";
    case '5':
        return "111100100111001001111";
    case '6':
        return "111100100111101101111";
    case '7':
        return "111001001010010010010";
    case '8':
        return "111101101111101101111";
    case '9':
        return "111101101111001001111";
    case 'A':
        return "010101101111101101101";
    case 'B':
        return "110101101110101101110";
    case 'C':
        return "111100100100100100111";
    case 'D':
        return "110101101101101101110";
    case 'E':
        return "111100100110100100111";
    case 'F':
        return "111100100110100100100";
    case 'G':
        return "111100100101101101111";
    case 'H':
        return "101101101111101101101";
    case 'I':
        return "111010010010010010111";
    case 'J':
        return "001001001001101101111";
    case 'K':
        return "101101110100110101101";
    case 'L':
        return "100100100100100100111";
    case 'M':
        return "101111111101101101101";
    case 'N':
        return "101111111111101101101";
    case 'O':
        return "111101101101101101111";
    case 'P':
        return "111101101111100100100";
    case 'Q':
        return "111101101101111001001";
    case 'R':
        return "110101101110110101101";
    case 'S':
        return "111100100111001001111";
    case 'T':
        return "111010010010010010010";
    case 'U':
        return "101101101101101101111";
    case 'V':
        return "101101101101101101010";
    case 'W':
        return "101101101101111111101";
    case 'X':
        return "101101010010010101101";
    case 'Y':
        return "101101101010010010010";
    case 'Z':
        return "111001010010010100111";
    case ':':
        return "000010010000010010000";
    case '.':
        return "000000000000000010010";
    case ',':
        return "000000000000000010100";
    case '-':
        return "000000000111000000000";
    case '=':
        return "000111000111000000000";
    case '_':
        return "000000000000000000111";
    case '/':
        return "001001010010010100100";
    case '?':
        return "111001001010010000010";
    case '>':
        return "100010001010001010100";
    case '<':
        return "001010100010100010001";
    case '[':
        return "110100100100100100110";
    case ']':
        return "011001001001001001011";
    case '!':
        return "010010010010010000010";
    case ' ':
        return "000000000000000000000";
    default:
        return "111001010010000010010";
    }
}

static void draw_char(char c, u32 x, u32 y, u32 color)
{
    const char *g = glyph(c);
    u32 row;
    u32 col;
    u32 scale = 3;
    for (row = 0; row < 7; row++)
    {
        for (col = 0; col < 3; col++)
        {
            if (g[row * 3 + col] == '1')
            {
                fill_rect(x + col * scale, y + row * scale, scale, scale, color);
            }
        }
    }
}

static void newline()
{
    cursor_x = 24;
    cursor_y += line_h;
    if (cursor_y + line_h >= boot->height)
    {
        console_clear();
    }
}

void console_init(BootInfo *boot_info)
{
    boot = boot_info;
    serial_init();
    console_clear();
}

void console_clear()
{
    u32 y;
    if (!boot)
        return;
    for (y = 0; y < boot->height; y++)
    {
        fill_rect(0, y, boot->width, 1, bg);
    }
    cursor_x = 24;
    cursor_y = 24;
}

void console_putchar(char c)
{
    if (c == '\n')
    {
        newline();
        serial_write_char('\n');
        return;
    }
    if (c == '\b')
    {
        if (cursor_x >= 24 + char_w)
        {
            cursor_x -= char_w;
            fill_rect(cursor_x, cursor_y, char_w, line_h, bg);
        }
        serial_write_char('\b');
        return;
    }
    if (cursor_x + char_w >= boot->width)
    {
        newline();
    }
    fill_rect(cursor_x, cursor_y, char_w, line_h, bg);
    draw_char(c, cursor_x, cursor_y, fg);
    serial_write_char(c);
    cursor_x += char_w;
}

void console_print(const char *text)
{
    while (*text)
        console_putchar(*text++);
}

void console_println(const char *text)
{
    console_print(text);
    console_putchar('\n');
}

void console_print_number(u64 value)
{
    char buffer[24];
    int pos = 0;
    if (value == 0)
    {
        console_putchar('0');
        return;
    }
    while (value > 0 && pos < 23)
    {
        buffer[pos++] = (char)('0' + (value % 10));
        value /= 10;
    }
    while (pos > 0)
        console_putchar(buffer[--pos]);
}

void console_print_hex(u64 value)
{
    static const char *digits = "0123456789ABCDEF";
    int shift;
    int started = 0;

    console_print("0x");
    for (shift = 60; shift >= 0; shift -= 4)
    {
        u8 digit = (u8)((value >> shift) & 0xF);
        if (digit != 0 || started || shift == 0)
        {
            started = 1;
            console_putchar(digits[digit]);
        }
    }
}

void console_set_color(u32 color)
{
    fg = color;
}

BootInfo *console_boot_info()
{
    return boot;
}
