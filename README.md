# UFCFWK-15-2 Operating Systems - Worksheet 2

Name: Usman Farooq
Student ID: 25021792

## Introduction

This repository has my work for Worksheet 2, where I built a small operating system. Part 1 covers booting with GRUB, calling C from assembly, and a framebuffer driver to show text on the screen. Part 2 adds keyboard input and a simple terminal.

All the work was done on csctcloud.uwe.ac.uk and the OS runs in QEMU.

## Repository Structure

The source folder has loader.asm, link.ld, kmain.c, io.s and the terminal (terminal.c and terminal.h). The drivers folder has the framebuffer driver, the keyboard driver, the PIC, the interrupt files and the header files. The iso folder has the GRUB files used to make the bootable image. The .gitignore stops the built files being uploaded.

## How to Build and Run

```bash
make
make run
make run-curses
make clean
```

make builds the kernel. make run builds the ISO and runs it in QEMU. make run-curses runs it in curses mode so the screen can be seen. make clean deletes the built files.

With make run, QEMU is stopped with Ctrl+C. In curses mode Ctrl+C does not work, so I open a second terminal, run telnet localhost 45454 and type quit.

# Part 1

## Task 1 - Booting the OS

The first kernel is written in assembly because there is no C stack or C library yet. It puts 0xCAFEBABE into eax and then loops forever.

```nasm
MAGIC_NUMBER equ 0x1BADB002
FLAGS        equ 0x0
CHECKSUM     equ -MAGIC_NUMBER

    dd MAGIC_NUMBER
    dd FLAGS
    dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE
.loop:
    jmp .loop
```

GRUB looks for the magic number to check the kernel is a real OS before it jumps to it. The checksum makes magic number + flags + checksum equal 0, which is how GRUB checks the header.

The linker script link.ld loads the kernel at 1 MB (0x00100000), because the memory below 1 MB is used by GRUB, the BIOS and memory-mapped I/O. ENTRY(loader) tells it to start at the loader label.

The kernel is copied into the iso folder with the GRUB files (stage2_eltorito and menu.lst), and genisoimage makes it into os.iso. The Makefile does all of this. make run starts QEMU and saves the CPU state to logQ.txt.

Because the kernel loops forever, I stopped QEMU and searched the log for CAFEBABE:

![Task 1 boot and CAFEBABE in the log](image.png)

GRUB shows "Booting 'os'" and loads the kernel at 0x100000. The log shows EAX=cafebabe, so the kernel booted and ran correctly.

## Task 2 - Calling C from Assembly

C functions need a stack. There is no OS to set one up, so loader.asm reserves 4 KB of memory and points esp at the end of it, because the stack grows downwards.

```nasm
KERNEL_STACK_SIZE equ 4096

section .bss
align 4
kernel_stack:
    resb KERNEL_STACK_SIZE

loader:
    mov esp, kernel_stack + KERNEL_STACK_SIZE
```

In kmain.c I wrote sum_of_three from chapter 3 of the book, and two of my own functions, multiply_two and max_of_two.

```c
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
```

To call a C function from assembly, the arguments are pushed from right to left and then call is used. The answer comes back in eax. After the call, add esp takes the arguments off the stack.

```nasm
push dword 3
push dword 2
push dword 1
call sum_of_three
add esp, 12
mov esi, eax
```

I saved each answer in a different register (esi and edi) so I could check them in the QEMU log. C functions do not change esi or edi, so the values stay the same.

The Makefile now uses the gcc flags from the worksheet. Flags like -nostdlib and -nostdinc are needed because there is no C library in the OS.

![Task 2 results in the QEMU log](image-1.png)

ESI=00000006 is sum_of_three(1, 2, 3) = 6. EDI=00000014 is multiply_two(4, 5) = 20 in hex. ESP is back at the top of the stack, so the arguments were removed correctly after each call. The results are also shown on the screen in Task 3, including max_of_two(7, 9) = 9.

## Task 3 - Framebuffer Driver

The framebuffer is memory-mapped I/O starting at 0x000B8000. The screen is 80 by 25, and each cell is 2 bytes: the character and its colour. In the colour byte, the background is the top 4 bits and the foreground is the bottom 4 bits.

```c
char *fb = (char *) 0x000B8000;

void fb_write_cell(unsigned int i, char c, unsigned char fg, unsigned char bg)
{
    fb[i] = c;
    fb[i + 1] = ((bg & 0x0F) << 4) | (fg & 0x0F);
}
```

The cursor is controlled through I/O ports instead of memory. C cannot use the out instruction, so I wrote outb in assembly in io.s, like in the book. The cursor position is 16 bits but outb sends 8 bits, so it is sent in two halves:

```c
void fb_move_cursor(unsigned short pos)
{
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, ((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, pos & 0x00FF);
}
```

Using these two functions from the book, I made a 2D API in frame_buffer.h. The driver keeps track of the cursor x and y and the current colours. The position in the framebuffer is y * 80 + x.

```c
void fb_clear(void);
void fb_move(unsigned short x, unsigned short y);
void fb_set_color(unsigned char fg, unsigned char bg);
void fb_write_char(char c);
void fb_write_string(char *str);
void fb_write_int(int num);
void fb_newline(void);
void fb_backspace(void);
```

fb_write_int gets each digit using % 10 and / 10. The digits come out backwards, so they are stored in an array and printed in reverse. Negative numbers print a minus sign first. When the cursor reaches the bottom, fb_newline scrolls the screen up one line.

The driver files are in the drivers folder and the Makefile builds them. I also added a run-curses rule with the command from the worksheet so the screen can be seen.

To test the driver I wrote a test kernel in kmain.c that uses every function. This test kernel was later replaced by the terminal in Part 2.

![Task 3 framebuffer test screen](image-2.png)

All parts of the API work:
- fb_clear cleared the screen and the title is white on blue, so background colours work.
- 6, 20 and 9 are the Task 2 results, and -1234 and 0 print correctly, so fb_write_int works.
- The green line and the yellow on red line show fb_set_color works.
- "abcX", then backspace, then "d" shows "abcd", so fb_backspace works.
- The text at x=50, y=18 and the bottom line at y=24 are in the right places, so fb_move works.

## Problems and Fixes in Part 1

- nasm could not find source/loader.asm because I made the file in the main folder by mistake. I moved it into source with mv.
- After adding the framebuffer driver, GRUB gave "Error 13: Invalid or unsupported executable format". The worksheet code has "section .text:" with a colon, so NASM named the section ".text:" instead of ".text". The linker script only collects ".text", so the magic number ended up at the end of the kernel. GRUB only looks in the first 8 KB, so once the kernel got bigger it could not find it. Removing the colon fixed it.
- I had put call kmain after jmp .loop, so it never ran. I moved it above the loop.
- The book's fb_write_cell puts the foreground in the top 4 bits, but those bits are the background. I swapped them so the colours are right.
- In curses mode the screen was broken because the terminal was too small. It needs to be at least 80 by 25, so I made the terminal bigger.

# Part 2

## Setup - Interrupts and the Keyboard

Part 2 adds keyboard input using interrupts. Before the tasks, I added the files from the worksheet.

I added inb to io.s. outb sends a byte to a port and inb reads a byte from a port, which is how the keyboard is read.

```nasm
inb:
    mov dx, [esp + 4]
    in al, dx
    ret
```

The PIC (Programmable Interrupt Controller) passes interrupts from devices to the CPU. By default device interrupts use numbers 0 to 15, but these clash with the CPU's own exceptions, so pic_remap moves them to 32 to 47. This makes the keyboard (IRQ 1) interrupt 33. The worksheet did not include pic.c, so I wrote it using the book and the OSDev wiki. At the end of pic_remap all device interrupts are masked, and interrupts_install_idt then unmasks only the keyboard. This stops the timer from firing interrupt 32, which has no handler and would crash the OS.

```c
outb(PIC_1_DATA, 0xFF);
outb(PIC_2_DATA, 0xFF);
```

The IDT (Interrupt Descriptor Table) tells the CPU which function to run for each interrupt. interrupts_install_idt puts interrupt_handler_33 in entry 33 and loads the table with lidt. Each entry stores the handler's address split into a low and high 16 bits.

When a key is pressed, interrupt_handler_33 in interrupt_asm.s pushes the interrupt number, saves all the registers, calls the C function interrupt_handler, restores the registers and returns with iret. The registers have to be saved because an interrupt can happen in the middle of any code.

The keyboard sends a scan code, not a letter. keyboard_read_scan_code reads it from port 0x60, and keyboard_scan_code_to_ascii turns it into a character. When a key is released the same code is sent with the top bit set (0x80), so those are ignored.

## Task 1 - Display Keyboard Input

The interrupt handler reads each scan code while port 0x64 says there is data, converts it to a character, and then handles backspace, enter and normal characters. At the end it calls pic_acknowledge, otherwise the PIC would not send any more keyboard interrupts.

```c
if (ascii == '\b') {
    fb_backspace();
} else if (ascii == '\n') {
    fb_newline();
} else if (ascii != 0) {
    fb_write_char(ascii);
}
```

The screen is cleared when the OS starts with fb_clear, and the clear command in Task 3 also clears it. When typing reaches the bottom of the screen, fb_newline scrolls it up.

I typed "hello 123", pressed backspace three times, pressed enter and typed "world":

![Task 1 keyboard input](image-3.png)

"123" was removed by backspace, enter moved to a new line, and "world" was shown, so all three cases work.

## Task 2 - Input Buffer API

For a terminal, other parts of the OS need to ask for input instead of the interrupt printing it straight away. So I changed the interrupt handler to store each character in a circular buffer, and wrote getc and readline to take characters out of it.

The circular buffer is an array of 256 characters with two positions. head is where the interrupt writes the next character and tail is where getc reads the next one. Both go back to 0 when they reach the end, so the array keeps being reused. If head and tail are the same, the buffer is empty. If the buffer is full, the new key is dropped so unread keys are not overwritten.

```c
static void buffer_add(u8int c)
{
    u32int next = (buffer_head + 1) % INPUT_BUFFER_SIZE;

    if (next != buffer_tail) {
        input_buffer[buffer_head] = c;
        buffer_head = next;
    }
}
```

getc waits until the buffer is not empty, then takes one character out. The interrupt can happen at any time, so getc turns interrupts off while it reads the buffer and moves tail, then turns them back on. head and tail are volatile so the compiler reads them from memory every time, because the interrupt changes them.

```c
char getc(void)
{
    char c;

    while (buffer_head == buffer_tail) {
    }

    disable_hardware_interrupts();
    c = input_buffer[buffer_tail];
    buffer_tail = (buffer_tail + 1) % INPUT_BUFFER_SIZE;
    enable_hardware_interrupts();

    return c;
}
```

readline calls getc until enter is pressed. It shows each character on the screen, handles backspace, and saves the line into the buffer it is given. It only stores size - 1 characters so there is always room for the 0 at the end of the string, and backspace cannot go back past the start of the line.

To test it I wrote a test kernel that reads a line and prints it with its length, and then reads into a buffer that only has room for 5 characters. This test kernel was later replaced by the terminal in Task 3.

![Task 2 getc and readline test](<Screenshot 2026-12-07 052918.png>)

"helloworld" was read with length 10, and "a b c" with length 5, so readline works and spaces are stored. When I typed "abcdefgh" into the small buffer, only "abcde" was stored, so the size limit works and extra keys are safely ignored.

## Task 3 - Terminal

The terminal shows a green myos> prompt, reads a line with readline, works out the command and runs it. It is in source/terminal.c.

Commands are stored in a table using the struct from the worksheet. Each entry has the command name and a pointer to the function that runs it, so adding a new command is just one more line in the table.

```c
struct command {
    const char *name;
    void (*function)(char *args);
};

static struct command commands[] = {
    {"help",     cmd_help},
    {"echo",     cmd_echo},
    {"clear",    cmd_clear},
    {"version",  cmd_version},
    {"shutdown", cmd_shutdown}
};
```

To split the input, run_command skips any spaces at the start, finds the end of the first word and puts a 0 there to end the command name. Everything after the spaces that follow is the arguments. So "echo hello world" gives the command "echo" and the arguments "hello world".

It then goes through the table and compares the name with each command. There is no C library in the OS, so I wrote my own str_equal instead of using strcmp. If a command matches, its function is called through the pointer. If nothing matches, it prints an error. If the input is empty it just shows the prompt again.

```c
for (c = 0; c < COMMAND_COUNT; c++) {
    if (str_equal(name, commands[c].name)) {
        commands[c].function(args);
        return;
    }
}
```

I added all five suggested commands. help shows the list, echo prints the text after it, clear clears the screen, version shows the OS version, and shutdown turns off interrupts and stops the system. The prompt is green as a small use of colour support.

I tested every command, an empty line, an unknown command and echo with no text:

![Task 3 terminal commands](<Screenshot 2026-12-07 054126.png>)

All the commands gave the right output. Pressing enter on an empty line just showed a new prompt, abc gave "Unknown command" with a hint, and echo on its own printed an empty line without crashing.

clear empties the screen and puts the prompt back at the top:

![Task 3 clear command](image-4.png)

After shutdown, typing does nothing because interrupts are turned off:

![Task 3 shutdown command](image-5.png)

## Problems and Fixes in Part 2

- The worksheet says to create types.h, but its code includes type.h. I named the file type.h so the worksheet code works without changes.
- The worksheet gives pic.h but not pic.c, so I wrote pic.c using the book and the OSDev wiki.
- keyboard.c uses u8int but does not include the file that defines it, so it would not compile. I added #include "keyboard.h".
- The worksheet's run-curses uses port 75454, but port numbers only go up to 65535, so I kept port 45454 from Part 1.
- At first only some of the keys I typed appeared. This was because -serial mon:stdio connected QEMU's serial port to the terminal as well as the curses display, so most key presses went to the serial port. Removing it from run-curses fixed it.
- In pic_remap I mask all interrupts and only unmask the keyboard. Otherwise the timer would fire interrupt 32, which has no handler, and the OS would crash.
- A few times a paste into a file was cut off (keyboard.c and the Makefile), which gave errors at the end of the file. I pasted the full file again.
- make run-curses closed straight away when an old QEMU was still running and using port 45454. I stopped it with pkill -u $USER qemu-system-i386.

## Conclusion

In this worksheet I built a small OS that boots with GRUB, calls C from assembly, writes to the screen with a framebuffer driver, reads the keyboard using interrupts, and runs a simple terminal. The main things I learned were how memory-mapped I/O and I/O ports are used to talk to hardware, how interrupts work with the IDT and the PIC, and why saving registers and acknowledging interrupts is important. I also had to fix several problems in the worksheet code, which helped me understand how each part works.

## Acknowledgements

- The worksheet code, the lecture material and The Little Book about OS Development were used for loader.asm, link.ld, the GRUB setup, io.s, the framebuffer functions, the interrupt files and the keyboard driver.
- pic_remap is based on the OSDev wiki (https://wiki.osdev.org/8259_PIC).
- I used Claude (AI) to help explain the concepts and to help write and debug the code. I have gone through all of the code and understand how it works.