#include "keyboard.h"
#include "console.h"
#include "interrupts.h"

// ============================================================================
// Keyboard Event Buffer (Circular)
// ============================================================================
#define KEYBOARD_BUFFER_SIZE 256

typedef struct
{
    KeyEvent events[KEYBOARD_BUFFER_SIZE];
    u32 read_pos;
    u32 write_pos;
} KeyboardBuffer;

static KeyboardBuffer kbd_buffer = {0};

// ============================================================================
// Scan Code Mapping
// ============================================================================

static char scancode_map[128] = {
    0,
    27,
    '1',
    '2',
    '3',
    '4',
    '5',
    '6',
    '7',
    '8',
    '9',
    '0',
    '-',
    '=',
    '\b',
    '\t',
    'q',
    'w',
    'e',
    'r',
    't',
    'y',
    'u',
    'i',
    'o',
    'p',
    '[',
    ']',
    '\n',
    0,
    'a',
    's',
    'd',
    'f',
    'g',
    'h',
    'j',
    'k',
    'l',
    ';',
    '\'',
    '`',
    0,
    '\\',
    'z',
    'x',
    'c',
    'v',
    'b',
    'n',
    'm',
    ',',
    '.',
    '/',
    0,
    '*',
    0,
    ' ',
    0,
};

static int extended_prefix = 0;

// ============================================================================
// Port I/O
// ============================================================================

static u8 inb(u16 port)
{
    u8 result;
    __asm__ volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

static void outb(u16 port, u8 value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

// ============================================================================
// Circular Buffer Operations
// ============================================================================

static void buffer_push(KeyEvent key)
{
    u32 next_write = (kbd_buffer.write_pos + 1) % KEYBOARD_BUFFER_SIZE;

    // Don't overwrite unread data
    if (next_write != kbd_buffer.read_pos)
    {
        kbd_buffer.events[kbd_buffer.write_pos] = key;
        kbd_buffer.write_pos = next_write;
    }
}

static int buffer_has_data(void)
{
    return kbd_buffer.read_pos != kbd_buffer.write_pos;
}

static KeyEvent buffer_pop(void)
{
    KeyEvent key = {0, 0};

    if (buffer_has_data())
    {
        key = kbd_buffer.events[kbd_buffer.read_pos];
        kbd_buffer.read_pos = (kbd_buffer.read_pos + 1) % KEYBOARD_BUFFER_SIZE;
    }

    return key;
}

// ============================================================================
// Keyboard IRQ1 Handler
// ============================================================================

static void keyboard_irq_handler(void)
{
    u8 scan;
    KeyEvent key;

    // Read scan code from keyboard data port
    scan = inb(0x60);

    // Handle extended prefix (0xE0)
    if (scan == 0xE0)
    {
        extended_prefix = 1;
        // Send EOI to PIC
        outb(0x20, 0x20);
        return;
    }

    // Ignore key release (bit 7 set)
    if (scan & 0x80)
    {
        extended_prefix = 0;
        outb(0x20, 0x20);
        return;
    }

    // Build scan code and ASCII
    if (extended_prefix)
    {
        key.scancode = (u16)(0xE000 | scan);
    }
    else
    {
        key.scancode = scan;
    }
    key.ascii = (scan < 128) ? scancode_map[scan] : 0;

    // Push to buffer
    buffer_push(key);

    extended_prefix = 0;

    // Send End-of-Interrupt to PIC
    outb(0x20, 0x20);
}

char keyboard_getchar()
{
    KeyEvent key;
    while (1)
    {
        // Wait for event in buffer
        if (buffer_has_data())
        {
            key = buffer_pop();
            if (key.ascii)
                return key.ascii;
        }
        else
        {
            __asm__ volatile("pause"); // Busy wait
        }
    }
}

void keyboard_readline(char *buffer, int max_len)
{
    int pos = 0;
    char c;
    while (1)
    {
        c = keyboard_getchar();
        if (c == '\n')
        {
            buffer[pos] = '\0';
            console_putchar('\n');
            return;
        }
        if (c == '\b')
        {
            if (pos > 0)
            {
                pos--;
                console_putchar('\b');
            }
        }
        else if (pos < max_len - 1)
        {
            buffer[pos++] = c;
            console_putchar(c);
        }
    }
}

// ============================================================================
// Interrupt-Driven API
// ============================================================================

void keyboard_init(void)
{
    // Register IRQ1 handler
    interrupts_set_irq_handler(1, (void *)keyboard_irq_handler);

    // Enable IRQ1 in PIC (unmask keyboard interrupt)
    // Get current mask
    u8 mask = inb(0x21);
    // Clear bit 1 (IRQ1)
    mask &= ~(1 << 1);
    // Write back
    outb(0x21, mask);
}

int keyboard_event_available(void)
{
    return buffer_has_data();
}

KeyEvent keyboard_read_event(void)
{
    return buffer_pop();
}

// Legacy API using interrupts
KeyEvent keyboard_read_key(void)
{
    KeyEvent key = {0, 0};
    while (1)
    {
        // Wait for event in buffer
        if (buffer_has_data())
        {
            key = buffer_pop();
            if (key.scancode)
                return key; // Return any key, not just ASCII
        }
        else
        {
            __asm__ volatile("pause");
        }
    }
}
