#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"
#include "source/terminal.h"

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
    interrupts_install_idt();
    enable_hardware_interrupts();

    terminal_run();
}