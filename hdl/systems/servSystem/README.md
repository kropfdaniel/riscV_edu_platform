# SERV System

This directory contains a small RISC-V SoC for the Gecko5 (ECP5) FPGA platform.
The system combines a SERV RV32I CPU with a Wishbone interconnect and memory-mapped
peripherals.

## System setup

- SERV RV32I bit-serial CPU with the `Zicsr` CSR extension
- 50 MHz system clock
- 32-bit Wishbone shared bus with a single CPU master
- 2 MiB XIP (execute-in-place) SPI Flash controller connected to the Gecko5 board's user flash
- 4 KiB internal SRAM
- General-purpose SPI controller with chip select 0 on Pmod 1 and chip select 1 on Pmod 2
- UART connected to the serial terminal on the attached PC (115200 8N1)
- PIC/timer16 interrupt support
- 10 x 12 RGB LED matrix

The XIP SPI interface is connected to the Gecko5 user flash. Software must be
compiled and written into that user flash before it can execute; the system
starts fetching instructions from `0x00000000` after reset.

## Limitations

- SERV has the RV32I base instruction set and the `Zicsr` CSR extension.
- The `M` multiplication/division extension and MDU interface are disabled.
- Compressed instructions are configured in the wrapper but currently do not
  work and remain open for investigation. Software must be compiled without the
  `C` extension.
- There is no hardware/debug interface and debugging is not supported.
- The SERV Wishbone wrapper does not implement `ERR_I`; the CPU therefore does not have
  a usable bus-error exception path even though individual slave modules can
  assert Wishbone `ERR_O`. Invalid or unmapped accesses must therefore be
  avoided by software.
- `LOCK_O`, `RTY_I`, CTI/BTE, and the Wishbone tagged-data signals are not
  implemented in this wrapper.
- Burst behavior and advanced Wishbone features are not exposed by the SERV
  wrapper.

## Memory map

| Range | Size | Device |
|---|---:|---|
| `0x00000000` - `0x001FFFFF` | 2 MiB | SPI NOR flash XIP |
| `0x40000000` - `0x40000FFF` | 4 KiB | Internal SRAM |
| `0x80000000` - `0x8000000F` | 16 B | SPI controller |
| `0x80000100` - `0x80000107` | 8 B | UART |
| `0x80000200` - `0x80000203` | 4 B | Interrupt/PIC status |
| `0x80000300` - `0x80000303` | 4 B | Timer16 |
| `0x80000800` - `0x80000FFF` | 2 KiB | RGB LED matrix |

Unmapped addresses produce a Wishbone error where the target slave implements
error signaling.

The general-purpose SPI and SPI XIP peripherals are documented in the module
folders:

- [SERV core](../../modules/serv/doc/README.md)
- [SPI XIP flash controller](../../modules/spiXip/doc/README.md)
- [SPI controller](../../modules/spi/doc/README.md)
- [UART](../../modules/uart/doc/README.md)
- [Timer16](../../modules/timer16/doc/RREADME.md)
- [RGB LED matrix](../../modules/leds/doc/leds.pdf)

### Interrupt controller, `0x80000200`

Read-only status register:

- Bit 0: UART interrupt pending
- Bit 1: Timer16 interrupt pending

The two peripheral interrupt lines are OR-combined and presented to the CPU.

## Software

A small hardware demo is available in `sw/demo/`. It demonstrates the SPI
peripheral by reading Pmod ACL acceleration data, displays the measured position
on the RGB LED matrix, and communicates through the UART. The demo is built
with firmware and linker scripts intended for execution from SPI XIP flash.

### RISC-V toolchain

Use an RV32 bare-metal GNU toolchain that provides `riscv64-unknown-elf-gcc`
and `riscv64-unknown-elf-objcopy`. The demo Makefile uses:

```sh
-march=rv32i_zicsr
-mabi=ilp32
```

Do not enable the `M`, `A`, or `C` architecture extensions for this system:

- `M` multiply/divide instructions are not implemented.
- Compressed instructions (`C`) are currently broken and must be disabled.
- The available interrupt and CSR behavior uses `Zicsr`.

Place the compiler and binutils in `PATH`, then build the demo from
`sw/demo/`:

```sh
make
```

The build produces the ELF and binary plus a VHDL firmware package under
`sw/demo/build/`. The linker places code and read-only data in XIP flash and
copies initialized data from flash into 4 KiB SRAM at runtime.

Before the demo or other software can run, it must be compiled and programmed
into the Gecko5 user flash. The system itself does not load firmware from an SD
card or other storage: after programming the user flash, reset the FPGA/board
and SERV starts fetching from the XIP flash at `0x00000000`.

### Programming the Gecko5 user flash

Build the demo firmware from the SERV System directory:

```sh
make -C sw/demo
```

Then use `sw/demo/build/firmware_pkg.vhdl` with the instructions in
[Gecko5-SPI-Flash-Programmer](https://github.com/kropfdaniel/Gecko5-SPI-Flash-Programmer) to program
the firmware into the Gecko5 user flash. This is separate from `make prog`,
which programs the FPGA bitstream.

## Building

Run the FPGA build from this directory:

```sh
make
```

The build pipeline is:

1. GHDL analyzes the VHDL sources.
2. Yosys synthesizes the design with GHDL.
3. nextpnr places and routes the ECP5-85K design.
4. ECPPACK creates the compressed bitstream.

Useful targets:

```sh
make synth  # synthesis only
make pnr    # place and route
make bit    # create the bitstream
make prog   # program the FPGA with openFPGALoader
make info   # display top level and source file list
make timing # print the recorded timing summary
make clean  # remove build artifacts
```

Required tools are GHDL, Yosys with the GHDL plugin, nextpnr for ECP5,
ECPPACK, and openFPGALoader for `make prog`. The Makefile targets the
ECP5-85K in CABGA381 packaging and uses `scripts/gecko5.lpf`.

After building, program `build/servSystem_top.bit` with:

```sh
make prog
```

A valid 2 MiB firmware image must first be present in the Gecko5 board's user
SPI flash.
The firmware and linker setup are kept separately in `sw/`.

## Verification and testing

The following system behavior has been exercised in simulation:

- SERV instruction execution while fetching code over SPI XIP
- 4 KiB SRAM word read/write and readback
- General-purpose SPI configuration, transfer, busy status, and MISO loopback
- UART configuration, transmit/receive FIFOs, physical loopback, and polling
- Timer16 and PIC interrupt delivery, including trap entry and interrupt clearing
- Timer-generated LED output on the matrix

Black-box integration testbenches are in `verification/`, while the interrupt
testbench is in `sw/interrupt_test/`.

Run the system testbenches from this directory with:

```sh
make test
```

The target runs the benches listed in `scripts/testbenches.txt`, including the
interrupt test with its simulation firmware. Waveforms, simulator logs, and
the generated simulation firmware are stored under `build/test/`.

The FPGA implementation has also been synthesized and placed/routed for the
ECP5-85K target. The post-routing result for the 50 MHz system clock is a
reported maximum frequency of 60.61 MHz in the recorded nextpnr run.
