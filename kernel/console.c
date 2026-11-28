#include "console.h"
#include "kernel.h"

static uint16_t *video_mem = (uint16_t *)VGA_ADDR;
static int cursor_x = 0;
static int cursor_y = 0;
static uint8_t current_color = 0x0F;

static void update_cursor(void) {
    uint16_t pos = cursor_y * VGA_WIDTH + cursor_x;
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

static void scroll(void) {
    if (cursor_y >= VGA_HEIGHT) {
        int lines = cursor_y - VGA_HEIGHT + 1;
        for (int i = 0; i < (VGA_HEIGHT - lines) * VGA_WIDTH; i++) {
            video_mem[i] = video_mem[i + lines * VGA_WIDTH];
        }
        for (int i = (VGA_HEIGHT - lines) * VGA_WIDTH; i < VGA_HEIGHT * VGA_WIDTH; i++) {
            video_mem[i] = (current_color << 8) | ' ';
        }
        cursor_y = VGA_HEIGHT - 1;
    }
}

void console_init(void) {
    video_mem = (uint16_t *)VGA_ADDR;
    cursor_x = 0;
    cursor_y = 0;
    current_color = (CONSOLE_LIGHT_GREY) | (CONSOLE_BLACK << 4);
    console_clear();
}

void console_set_color(uint8_t fg, uint8_t bg) {
    current_color = fg | (bg << 4);
}

void console_clear(void) {
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        video_mem[i] = (current_color << 8) | ' ';
    }
    cursor_x = 0;
    cursor_y = 0;
    update_cursor();
}

void console_set_cursor(int x, int y) {
    cursor_x = x;
    cursor_y = y;
    update_cursor();
}

int console_get_x(void) { return cursor_x; }
int console_get_y(void) { return cursor_y; }

void console_scroll(int lines) {
    for (int i = 0; i < (VGA_HEIGHT - lines) * VGA_WIDTH; i++) {
        video_mem[i] = video_mem[i + lines * VGA_WIDTH];
    }
    for (int i = (VGA_HEIGHT - lines) * VGA_WIDTH; i < VGA_HEIGHT * VGA_WIDTH; i++) {
        video_mem[i] = (current_color << 8) | ' ';
    }
    if (cursor_y >= lines) cursor_y -= lines;
    else cursor_y = 0;
    update_cursor();
}

static int (*redirect_hook)(char c) = 0;

void console_set_redirect(int (*hook)(char c)) {
    redirect_hook = hook;
}

void console_putc(char c, uint8_t color) {
    if (redirect_hook) {
        if (redirect_hook(c)) {
            return;
        }
    }
    switch (c) {
        case '\n':
            cursor_x = 0;
            cursor_y++;
            break;
        case '\r':
            cursor_x = 0;
            break;
        case '\t':
            cursor_x = (cursor_x + 8) & ~7;
            break;
        case '\b':
            if (cursor_x > 0) {
                cursor_x--;
                video_mem[cursor_y * VGA_WIDTH + cursor_x] = (color << 8) | ' ';
            }
            break;
        default:
            if (c >= 32) {
                video_mem[cursor_y * VGA_WIDTH + cursor_x] = (color << 8) | c;
                cursor_x++;
            }
            break;
    }
    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
    }
    scroll();
    update_cursor();
}

void console_puts(const char *s, uint8_t color) {
    while (*s) {
        console_putc(*s++, color);
    }
}

static uint32_t format_unsigned(uint64_t val, char *buf, uint32_t cap,
                                uint32_t base, int upper) {
    char tmp[21];
    uint32_t n = 0;
    do {
        uint32_t digit = (uint32_t)(val % base);
        tmp[n++] = digit < 10 ? (char)('0' + digit)
                              : (char)((upper ? 'A' : 'a') + digit - 10);
        val /= base;
    } while (val > 0 && n < sizeof(tmp));

    if (n > cap - 1) n = cap - 1;
    for (uint32_t i = 0; i < n; i++) buf[i] = tmp[n - 1 - i];
    buf[n] = '\0';
    return n;
}

static uint32_t format_signed(int64_t val, char *buf, uint32_t cap) {
    uint32_t n = 0;
    if (val < 0) {
        if (cap < 2) return 0;
        buf[n++] = '-';
        uint64_t mag = (uint64_t)(-(val + 1)) + 1;
        n += format_unsigned(mag, buf + n, cap - n, 10, 0);
    } else {
        n = format_unsigned((uint64_t)val, buf, cap, 10, 0);
    }
    return n;
}

static void print_padded(const char *text, uint32_t len, uint32_t width,
                         int left_align, int zero_pad, uint8_t color) {
    uint32_t pad = width > len ? width - len : 0;
    if (pad > 64) pad = 64;

    if (!left_align && zero_pad && text[0] == '-') {
        console_putc('-', color);
        text++;
        len--;
        for (uint32_t i = 0; i < pad; i++) console_putc('0', color);
        console_puts(text, color);
        return;
    }

    if (!left_align) {
        for (uint32_t i = 0; i < pad; i++)
            console_putc(zero_pad ? '0' : ' ', color);
    }
    console_puts(text, color);
    if (left_align) {
        for (uint32_t i = 0; i < pad; i++) console_putc(' ', color);
    }
}

void console_vprintf(const char *fmt, va_list args) {
    uint8_t color = current_color;
    while (*fmt) {
        if (*fmt != '%') {
            console_putc(*fmt++, color);
            continue;
        }

        const char *spec_start = ++fmt;
        int left_align = 0;
        int zero_pad = 0;
        while (*fmt == '-' || *fmt == '0') {
            if (*fmt == '-') left_align = 1;
            if (*fmt == '0') zero_pad = 1;
            fmt++;
        }

        uint32_t width = 0;
        while (*fmt >= '0' && *fmt <= '9') {
            if (width < 64) width = width * 10 + (uint32_t)(*fmt - '0');
            fmt++;
        }
        if (width > 64) width = 64;

        char buf[32];
        const char *text = buf;
        uint32_t len = 0;
        switch (*fmt) {
            case 's': {
                const char *s = __builtin_va_arg(args, const char *);
                if (!s) s = "(null)";
                len = 0;
                while (s[len]) len++;
                text = s;
                break;
            }
            case 'd':
                len = format_signed(__builtin_va_arg(args, int64_t),
                                    buf, sizeof(buf));
                break;
            case 'u':
                len = format_unsigned(__builtin_va_arg(args, uint64_t),
                                      buf, sizeof(buf), 10, 0);
                break;
            case 'x':
                len = format_unsigned(__builtin_va_arg(args, uint64_t),
                                      buf, sizeof(buf), 16, 0);
                break;
            case 'c':
                buf[0] = (char)__builtin_va_arg(args, int);
                buf[1] = '\0';
                len = 1;
                break;
            case '%':
                buf[0] = '%';
                buf[1] = '\0';
                len = 1;
                break;
            default:
                console_putc('%', color);
                while (spec_start <= fmt && *spec_start) {
                    console_putc(*spec_start++, color);
                }
                fmt++;
                continue;
        }

        print_padded(text, len, width, left_align, zero_pad, color);
        fmt++;
    }
}

void console_printf(const char *fmt, ...) {
    va_list args;
    __builtin_va_start(args, fmt);
    console_vprintf(fmt, args);
    __builtin_va_end(args);
}
