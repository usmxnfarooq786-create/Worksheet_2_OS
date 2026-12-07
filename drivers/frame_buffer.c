#include "io.h"
#include "frame_buffer.h"

#define FB_COMMAND_PORT      0x3D4
#define FB_DATA_PORT         0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15

#define FB_WIDTH  80
#define FB_HEIGHT 25

char *fb = (char *) 0x000B8000;

static unsigned short cursor_x = 0;
static unsigned short cursor_y = 0;
static unsigned char fb_fg = FB_LIGHT_GREY;
static unsigned char fb_bg = FB_BLACK;

void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg)
{
    fb[i] = c;
    fb[i + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}

void fb_move_cursor(unsigned short pos)
{
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, ((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0x00FF);
}

static void fb_update_cursor(void)
{
    fb_move_cursor(cursor_y * FB_WIDTH + cursor_x);
}

static void fb_scroll(void)
{
    unsigned int i;

    for (i = 0; i < (FB_HEIGHT - 1) * FB_WIDTH; i++) {
        fb[i * 2] = fb[(i + FB_WIDTH) * 2];
        fb[i * 2 + 1] = fb[(i + FB_WIDTH) * 2 + 1];
    }

    for (i = (FB_HEIGHT - 1) * FB_WIDTH; i < FB_HEIGHT * FB_WIDTH; i++) {
        fb_write_cell(i * 2, ' ', fb_fg, fb_bg);
    }
}

void fb_clear(void)
{
    unsigned int i;

    for (i = 0; i < FB_WIDTH * FB_HEIGHT; i++) {
        fb_write_cell(i * 2, ' ', fb_fg, fb_bg);
    }
    cursor_x = 0;
    cursor_y = 0;
    fb_update_cursor();
}

void fb_move(unsigned short x, unsigned short y)
{
    if (x >= FB_WIDTH) {
        x = FB_WIDTH - 1;
    }
    if (y >= FB_HEIGHT) {
        y = FB_HEIGHT - 1;
    }
    cursor_x = x;
    cursor_y = y;
    fb_update_cursor();
}

void fb_set_color(unsigned char fg, unsigned char bg)
{
    fb_fg = fg;
    fb_bg = bg;
}

void fb_newline(void)
{
    cursor_x = 0;
    cursor_y++;
    if (cursor_y >= FB_HEIGHT) {
        fb_scroll();
        cursor_y = FB_HEIGHT - 1;
    }
    fb_update_cursor();
}

void fb_write_char(char c)
{
    if (c == '\n') {
        fb_newline();
        return;
    }

    fb_write_cell((cursor_y * FB_WIDTH + cursor_x) * 2, c, fb_fg, fb_bg);
    cursor_x++;

    if (cursor_x >= FB_WIDTH) {
        fb_newline();
    } else {
        fb_update_cursor();
    }
}

void fb_write_string(char *str)
{
    int i = 0;

    while (str[i] != 0) {
        fb_write_char(str[i]);
        i++;
    }
}

void fb_write_int(int num)
{
    char digits[12];
    int i = 0;
    unsigned int n;

    if (num == 0) {
        fb_write_char('0');
        return;
    }

    if (num < 0) {
        fb_write_char('-');
        n = 0u - (unsigned int) num;
    } else {
        n = (unsigned int) num;
    }

    while (n > 0) {
        digits[i] = '0' + (n % 10);
        n = n / 10;
        i++;
    }

    while (i > 0) {
        i--;
        fb_write_char(digits[i]);
    }
}

void fb_backspace(void)
{
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {
        cursor_y--;
        cursor_x = FB_WIDTH - 1;
    }
    fb_write_cell((cursor_y * FB_WIDTH + cursor_x) * 2, ' ', fb_fg, fb_bg);
    fb_update_cursor();
}