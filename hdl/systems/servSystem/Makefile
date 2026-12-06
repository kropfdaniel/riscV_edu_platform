# --- Configuration ---
MODULES_DIR    			:= ../../modules
SCRIPTS_DIR    			:= scripts
BUILD_DIR      			:= build
VHDL_LIST_FILE 			:= filesVHDL.txt
TESTBENCH_LIST_FILE 	:= testbenches.txt
LPF            			:= $(SCRIPTS_DIR)/gecko5.lpf
GHDL_FLAGS     			:= --std=08
THREADS        			?= 7
TEST_BUILD_DIR 			:= $(BUILD_DIR)/test
TEST_FIRMWARE_BUILD_DIR := $(abspath $(TEST_BUILD_DIR)/firmware)
TEST_LOG_DIR 			:= $(TEST_BUILD_DIR)/logs

# --- Read project metadata (ignores blank lines, # comments, and CR) ---
read_lines = $(shell tr -d '\r' < $(1) | grep -vE '^\s*(#|$$)')

TOP     := $(strip $(call read_lines,$(SCRIPTS_DIR)/toplevel.txt))
MODULES := $(call read_lines,$(SCRIPTS_DIR)/modules.txt)
TESTBENCH_FILES := $(call read_lines,$(SCRIPTS_DIR)/$(TESTBENCH_LIST_FILE))
TESTBENCH_ENTITIES := $(basename $(notdir $(TESTBENCH_FILES)))
TESTBENCH_COUNT := $(words $(TESTBENCH_ENTITIES))

# Read <dir>/scripts/filesVHDL.txt and prepend <dir>/ (omit prefix for ".")
define read_vhdl_list
$(if $(filter .,$(1)),\
	$(call read_lines,$(SCRIPTS_DIR)/$(VHDL_LIST_FILE)),\
	$(addprefix $(1)/,$(call read_lines,$(1)/$(SCRIPTS_DIR)/$(VHDL_LIST_FILE))))
endef

FILE_LISTS := \
	$(SCRIPTS_DIR)/toplevel.txt \
	$(SCRIPTS_DIR)/modules.txt \
	$(SCRIPTS_DIR)/$(VHDL_LIST_FILE) \
	$(foreach m,$(MODULES),$(MODULES_DIR)/$(m)/$(SCRIPTS_DIR)/$(VHDL_LIST_FILE))

# $(sort ...) deduplicates paths; ghdl -i / -m resolves compile order automatically
VHDL_FILES := $(sort \
	$(foreach m,$(MODULES),$(call read_vhdl_list,$(MODULES_DIR)/$(m))) \
	$(call read_vhdl_list,.))

# --- Build artifacts ---
JSON   	  := $(BUILD_DIR)/$(TOP).json
CONFIG 	  := $(BUILD_DIR)/$(TOP).config
BIT    	  := $(BUILD_DIR)/$(TOP).bit
GHDL_WORK := $(BUILD_DIR)/work-obj08.cf

.PHONY: all synth pnr bit prog test test-firmware-sim info timing clean

all: bit

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Analyze the base system once for both simulation and synthesis.
$(GHDL_WORK): $(VHDL_FILES) $(FILE_LISTS) | $(BUILD_DIR)
	rm -f $@
	ghdl -i $(GHDL_FLAGS) --workdir=$(BUILD_DIR) $(VHDL_FILES)
	ghdl -m $(GHDL_FLAGS) --workdir=$(BUILD_DIR) -o $(BUILD_DIR)/$(TOP) $(TOP)

# 1. Synthesize the analyzed design
$(JSON): $(VHDL_FILES) $(FILE_LISTS) | $(BUILD_DIR) $(GHDL_WORK)
	yosys -m ghdl.so -p "ghdl $(GHDL_FLAGS) --workdir=$(BUILD_DIR) $(TOP); synth_ecp5 -top $(TOP) -json $@"

# 2. Place & Route
$(CONFIG): $(JSON) $(LPF)
	nextpnr-ecp5 --threads $(THREADS) --timing-allow-fail --85k --package CABGA381 \
		--json $< --lpf $(LPF) --textcfg $@ --log $(BUILD_DIR)/nextpnr.log

# 3. Pack Bitstream
$(BIT): $(CONFIG)
	ecppack --compress --freq 62.0 --input $< --bit $@

# --- User targets ---
synth: $(JSON)
pnr:   $(CONFIG)
bit:   $(BIT)

prog: $(BIT)
	openFPGALoader $<

test: test-firmware-sim $(GHDL_WORK)
	@mkdir -p $(TEST_LOG_DIR)
	@if ghdl -i $(GHDL_FLAGS) --workdir=$(BUILD_DIR) \
		$(TESTBENCH_FILES) $(TEST_FIRMWARE_BUILD_DIR)/firmware_sim_pkg.vhdl \
		>$(TEST_LOG_DIR)/import.log 2>&1; then \
		:; \
	else \
		cat $(TEST_LOG_DIR)/import.log; \
		echo "GHDL testbench import failed; see $(TEST_LOG_DIR)/import.log"; \
		exit 1; \
	fi
	@failures=0; \
	index=0; \
	for tb in $(TESTBENCH_ENTITIES); do \
		index=$$((index + 1)); \
		log="$(TEST_LOG_DIR)/$$tb.log"; \
		if ghdl -m $(GHDL_FLAGS) --workdir=$(BUILD_DIR) \
			-o $(TEST_BUILD_DIR)/$$tb "$$tb" >"$$log" 2>&1 && \
			$(TEST_BUILD_DIR)/$$tb --assert-level=error \
				--wave=$(TEST_BUILD_DIR)/$$tb.ghw >>"$$log" 2>&1; then \
			printf '✅ PASS %s (%s/%s)\n' "$$tb" "$$index" "$(TESTBENCH_COUNT)"; \
		else \
			printf '❌ FAIL %s (%s/%s; see %s)\n' \
				"$$tb" "$$index" "$(TESTBENCH_COUNT)" "$$log"; \
			failures=1; \
		fi; \
	done; \
	printf 'Simulator logs: %s\n' '$(TEST_LOG_DIR)'; \
	exit $$failures

test-firmware-sim:
	@mkdir -p $(TEST_LOG_DIR)
	@if $(MAKE) -s --no-print-directory -C sw/interrupt_test/firmware \
		BUILD_DIR=$(TEST_FIRMWARE_BUILD_DIR) \
		$(TEST_FIRMWARE_BUILD_DIR)/firmware_sim_pkg.vhdl \
		>$(TEST_LOG_DIR)/firmware-build.log 2>&1; then \
		:; \
	else \
		cat $(TEST_LOG_DIR)/firmware-build.log; \
		echo "Simulation firmware build failed; see $(TEST_LOG_DIR)/firmware-build.log"; \
		exit 1; \
	fi

info:
	@echo "TOP:        $(TOP)"
	@echo "MODULES:    $(MODULES)"
	@echo "LPF:        $(LPF)"
	@echo "VHDL_FILES:"
	@for f in $(VHDL_FILES); do echo "  $$f"; done

timing:
	@if test -f $(BUILD_DIR)/nextpnr.log; then \
		grep -E 'Max frequency for clock' $(BUILD_DIR)/nextpnr.log | tail -n 1; \
		grep -E 'Total LUT4s:|Total DFFs:|DP16KD:|MULT18X18D:' $(BUILD_DIR)/nextpnr.log | head -n 4 | sed 's/^Info: *//' || true; \
	else \
		echo "run 'make' first"; \
	fi

clean:
	rm -rf $(BUILD_DIR)