#include "drivers/frame_buffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"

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
    fb_write_string("Keyboard test - type something:");
    fb_newline();

    interrupts_install_idt();
    enable_hardware_interrupts();

    while (1) {
    }
}