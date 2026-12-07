OBJECTS = source/loader.o

AS = nasm
ASFLAGS = -f elf
LDFLAGS = -T ./source/link.ld -melf_i386

all: kernel.elf

kernel.elf: $(OBJECTS)
	ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

os.iso: kernel.elf
	cp kernel.elf iso/boot/kernel.elf
	genisoimage -R \
		-b boot/grub/stage2_eltorito \
		-no-emul-boot \
		-boot-load-size 4 \
		-A os \
		-input-charset utf8 \
		-quiet \
		-boot-info-table \
		-o os.iso \
		iso

run: os.iso
	qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

%.o: %.asm
	$(AS) $(ASFLAGS) $< -o $@

clean:
	rm -rf source/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt

.PHONY: all run clean