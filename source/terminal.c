#include "terminal.h"
#include "drivers/type.h"
#include "drivers/frame_buffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"

#define INPUT_SIZE 80

struct command {
    const char *name;
    void (*function)(char *args);
};

static void cmd_help(char *args);
static void cmd_echo(char *args);
static void cmd_clear(char *args);
static void cmd_version(char *args);
static void cmd_shutdown(char *args);

static struct command commands[] = {
    {"help",     cmd_help},
    {"echo",     cmd_echo},
    {"clear",    cmd_clear},
    {"version",  cmd_version},
    {"shutdown", cmd_shutdown}
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static int str_equal(const char *a, const char *b)
{
    int i = 0;

    while (a[i] != 0 && b[i] != 0) {
        if (a[i] != b[i]) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

static void cmd_help(char *args)
{
    (void) args;
    fb_write_string("Available commands:");
    fb_newline();
    fb_write_string("  help            - show this list");
    fb_newline();
    fb_write_string("  echo [text]     - display the text");
    fb_newline();
    fb_write_string("  clear           - clear the screen");
    fb_newline();
    fb_write_string("  version         - show the OS version");
    fb_newline();
    fb_write_string("  shutdown        - stop the system");
    fb_newline();
}

static void cmd_echo(char *args)
{
    fb_write_string(args);
    fb_newline();
}

static void cmd_clear(char *args)
{
    (void) args;
    fb_clear();
}

static void cmd_version(char *args)
{
    (void) args;
    fb_write_string("MyOS version 1.0");
    fb_newline();
}

static void cmd_shutdown(char *args)
{
    (void) args;
    fb_write_string("Shutting down. It is now safe to close QEMU.");
    fb_newline();
    disable_hardware_interrupts();
    while (1) {
    }
}

static void run_command(char *input)
{
    char *name;
    char *args;
    u32int i = 0;
    u32int c;

    while (input[i] == ' ') {
        i++;
    }

    if (input[i] == 0) {
        return;
    }

    name = &input[i];

    while (input[i] != 0 && input[i] != ' ') {
        i++;
    }

    if (input[i] == ' ') {
        input[i] = 0;
        i++;
        while (input[i] == ' ') {
            i++;
        }
    }

    args = &input[i];

    for (c = 0; c < COMMAND_COUNT; c++) {
        if (str_equal(name, commands[c].name)) {
            commands[c].function(args);
            return;
        }
    }

    fb_write_string("Unknown command: ");
    fb_write_string(name);
    fb_newline();
    fb_write_string("Type 'help' to see the available commands.");
    fb_newline();
}

void terminal_run(void)
{
    char input[INPUT_SIZE];

    fb_set_color(FB_LIGHT_GREY, FB_BLACK);
    fb_clear();
    fb_write_string("Welcome to MyOS. Type 'help' to see the commands.");
    fb_newline();
    fb_newline();

    while (1) {
        fb_set_color(FB_LIGHT_GREEN, FB_BLACK);
        fb_write_string("myos> ");
        fb_set_color(FB_LIGHT_GREY, FB_BLACK);

        readline(input, INPUT_SIZE);
        run_command(input);
    }
}