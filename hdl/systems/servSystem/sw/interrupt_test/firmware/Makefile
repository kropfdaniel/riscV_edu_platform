CC        = riscv64-unknown-elf-gcc
OBJCOPY   = riscv64-unknown-elf-objcopy
BUILD_DIR = build
CFLAGS    = -march=rv32i_zicsr -mabi=ilp32 -O2 -ffreestanding -nostartfiles -nostdlib -T linker.ld

FIRMWARE_ELF = $(BUILD_DIR)/firmware.elf
FIRMWARE_BIN = $(BUILD_DIR)/firmware.bin
FIRMWARE_PKG = $(BUILD_DIR)/firmware_pkg.vhdl
FIRMWARE_SIM_ELF = $(BUILD_DIR)/firmware_sim.elf
FIRMWARE_SIM_BIN = $(BUILD_DIR)/firmware_sim.bin
FIRMWARE_SIM_PKG = $(BUILD_DIR)/firmware_sim_pkg.vhdl

all: $(FIRMWARE_ELF) $(FIRMWARE_BIN) $(FIRMWARE_PKG) \
     $(FIRMWARE_SIM_ELF) $(FIRMWARE_SIM_BIN) $(FIRMWARE_SIM_PKG)

$(BUILD_DIR):
	mkdir -p $@

$(FIRMWARE_ELF): start.S main.c linker.ld | $(BUILD_DIR)
	$(CC) $(CFLAGS) start.S main.c -o $@

$(FIRMWARE_SIM_ELF): start.S main.c linker.ld | $(BUILD_DIR)
	$(CC) $(CFLAGS) -DSIM start.S main.c -o $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD_DIR)/%_pkg.vhdl: $(BUILD_DIR)/%.bin ../../tools/bin_to_vhdl.py
	python3 ../../tools/bin_to_vhdl.py $< $@

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean