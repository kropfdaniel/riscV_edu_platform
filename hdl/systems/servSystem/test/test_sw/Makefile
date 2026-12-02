CC      = riscv64-unknown-elf-gcc
OBJCOPY = riscv64-unknown-elf-objcopy
CFLAGS  = -march=rv32i_zicsr -mabi=ilp32 -O2 -ffreestanding -nostartfiles -nostdlib -Ilib -T linker.ld
LIB_SOURCES = $(wildcard lib/*.c)
ROM_GENERATOR = ../interrupt_test/firmware/generate_rom.py

all: firmware_pkg.vhdl

firmware.elf: start.S main.c $(LIB_SOURCES) linker.ld
	$(CC) $(CFLAGS) start.S main.c $(LIB_SOURCES) -lgcc -o $@

%.bin: %.elf
	$(OBJCOPY) -O binary $< $@

%_pkg.vhdl: %.bin $(ROM_GENERATOR)
	python3 $(ROM_GENERATOR) $< $@

clean:
	rm -f firmware.elf firmware.bin firmware_pkg.vhdl \
	      firmware_sim_pkg.vhdl

.PHONY: all clean