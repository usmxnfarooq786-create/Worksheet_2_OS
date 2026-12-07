# UFCFWK-15-2 Operating Systems - Worksheet 2

Name: Usman Farooq
Student ID: 25021792

## Introduction

This repository has my work for Worksheet 2, where I built a small operating system. Part 1 covers booting with GRUB, calling C from assembly, and a framebuffer driver to show text on the screen. Part 2 adds keyboard input and a simple terminal.

All the work was done on csctcloud.uwe.ac.uk and the OS runs in QEMU.

## Repository Structure

The source folder has loader.asm, link.ld, kmain.c and io.s. The drivers folder has the framebuffer driver and the header files. The iso folder has the GRUB files used to make the bootable image. The .gitignore stops the built files being uploaded.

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

To test the driver I wrote a test kernel in kmain.c that uses every function:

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