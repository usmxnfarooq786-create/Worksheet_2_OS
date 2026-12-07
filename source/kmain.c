#include "drivers/frame_buffer.h"

int sum_of_three(int arg1, int arg2, int arg3)
{
    return arg1 + arg2 + arg3;
}

int multiply_two(int a, int b)
{
    return a * b;
}

int max_of_two(int a, int b)
{
    if (a > b) {
        return a;
    }
    return b;
}

void kmain(void)
{
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_clear();

    fb_set_color(FB_WHITE, FB_BLUE);
    fb_write_string("Welcome to my Tiny OS");
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_newline();
    fb_newline();

    fb_write_string("sum_of_three(1, 2, 3) = ");
    fb_write_int(sum_of_three(1, 2, 3));
    fb_newline();

    fb_write_string("multiply_two(4, 5) = ");
    fb_write_int(multiply_two(4, 5));
    fb_newline();

    fb_write_string("max_of_two(7, 9) = ");
    fb_write_int(max_of_two(7, 9));
    fb_newline();

    fb_write_string("Negative number: ");
    fb_write_int(-1234);
    fb_newline();

    fb_write_string("Zero: ");
    fb_write_int(0);
    fb_newline();
    fb_newline();

    fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
    fb_write_string("Green text on black");
    fb_newline();

    fb_set_color(FB_YELLOW, FB_RED);
    fb_write_string("Yellow text on red");
    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_newline();
    fb_newline();

    fb_write_string("Backspace test: abcX");
    fb_backspace();
    fb_write_char('d');
    fb_newline();

    fb_move(50, 18);
    fb_write_string("Moved to x=50, y=18");

    fb_move(0, 24);
    fb_write_string("Bottom line (y=24)");
}