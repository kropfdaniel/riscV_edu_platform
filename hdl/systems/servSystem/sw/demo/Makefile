CC      = riscv64-unknown-elf-gcc
OBJCOPY = riscv64-unknown-elf-objcopy
BUILD_DIR = build
CFLAGS  = -march=rv32i_zicsr -mabi=ilp32 -O2 -ffreestanding -nostartfiles -nostdlib -Ilib -T linker.ld
LIB_SOURCES = $(wildcard lib/*.c)
ROM_GENERATOR = ../interrupt_test/firmware/generate_rom.py

FIRMWARE_ELF = $(BUILD_DIR)/firmware.elf
FIRMWARE_BIN = $(BUILD_DIR)/firmware.bin
FIRMWARE_PKG = $(BUILD_DIR)/firmware_pkg.vhdl

all: $(FIRMWARE_ELF) $(FIRMWARE_BIN) $(FIRMWARE_PKG)

$(BUILD_DIR):
	mkdir -p $@

$(FIRMWARE_ELF): start.S main.c $(LIB_SOURCES) linker.ld | $(BUILD_DIR)
	$(CC) $(CFLAGS) start.S main.c $(LIB_SOURCES) -lgcc -o $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%_pkg.vhdl: $(BUILD_DIR)/%.bin $(ROM_GENERATOR)
	python3 $(ROM_GENERATOR) $< $@

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean