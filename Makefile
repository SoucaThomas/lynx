# Lynx fixed-wing UAV flight controller - bare-metal STM32F411CEU6.
#
# GNU Make drives arm-none-eabi-gcc against a custom linker script and 
# startup, linking libopencm3 for peripheral access. Run inside the Nix 
# dev shell (`nix develop`) so the toolchain is pinned.

# ---- Project ---------------------------------------------------------------
TARGET   := lynx
BUILD    := build
SRC_DIR  := src

# ---- Toolchain -------------------------------------------------------------
CROSS    := arm-none-eabi-
CC       := $(CROSS)gcc
OBJCOPY  := $(CROSS)objcopy
SIZE     := $(CROSS)size
GDB      := $(CROSS)gdb

# ---- Third-party -----------------------------------------------------------
OPENCM3_DIR := third_party/libopencm3
OPENCM3_LIB := $(OPENCM3_DIR)/lib/libopencm3_stm32f4.a
FREERTOS_DIR := third_party/FreeRTOS-Kernel

# ---- CPU / architecture (STM32F411 = Cortex-M4F, single-precision FPU) -----
# fpv4-sp-d16 + hard float matches the F411 FPU and libopencm3's stm32/f4 build,
# so our objects and the archive share one ABI.
ARCH_FLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16

# ---- Compiler flags --------------------------------------------------------
# -DSTM32F4 selects the libopencm3 device family headers.
CFLAGS := $(ARCH_FLAGS) \
          -std=c11 -O2 -g3 \
          -Wall -Wextra -Werror \
          -ffunction-sections -fdata-sections \
          -fno-common -fstack-usage \
          -DSTM32F4 \
          -I$(SRC_DIR) \
          -I$(OPENCM3_DIR)/include \
          -MMD -MP

# ---- Linker flags ----------------------------------------------------------
# -nostartfiles: we provide our own reset_handler/vector table in startup.c.
# nano/nosys specs pull in newlib-nano and stub syscalls. --gc-sections drops
# the unused IRQ defaults and any unreferenced libopencm3 code.
# --no-warn-rwx-segments: .text (X) and the .data init image (W) share one FLASH
# PT_LOAD, which binutils flags RWX. Harmless on a no-MMU Cortex-M (no segment
# permission enforcement); silence the cosmetic warning.
LDSCRIPT := linker/stm32f411xe.ld
LDFLAGS := $(ARCH_FLAGS) \
           -T$(LDSCRIPT) \
           -nostartfiles \
           --specs=nano.specs --specs=nosys.specs \
           -Wl,--gc-sections \
           -Wl,--no-warn-rwx-segments \
           -Wl,-Map=$(BUILD)/$(TARGET).map \
           -L$(OPENCM3_DIR)/lib
# -lm: the attitude filter uses sqrtf/atan2f/asinf (newlib libm).
LDLIBS := -lopencm3_stm32f4 -lm

# ---- Sources ---------------------------------------------------------------
SOURCES := $(wildcard $(SRC_DIR)/*.c) \
           $(wildcard $(SRC_DIR)/drivers/*.c) $(wildcard $(SRC_DIR)/drivers/*/*.c) \
           $(wildcard $(SRC_DIR)/tasks/*.c) $(wildcard $(SRC_DIR)/tasks/*/*.c) \
           $(wildcard $(SRC_DIR)/proto/*.c)

USE_FREERTOS ?= 1
ifeq ($(USE_FREERTOS),1)
  CFLAGS += -I$(FREERTOS_DIR)/include \
            -I$(FREERTOS_DIR)/portable/GCC/ARM_CM4F
  SOURCES += $(FREERTOS_DIR)/tasks.c \
             $(FREERTOS_DIR)/list.c \
             $(FREERTOS_DIR)/queue.c \
             $(FREERTOS_DIR)/timers.c \
             $(FREERTOS_DIR)/event_groups.c \
             $(FREERTOS_DIR)/portable/GCC/ARM_CM4F/port.c \
             $(FREERTOS_DIR)/portable/MemMang/heap_4.c
endif

# Mirror the source tree under build/ to keep object paths unique.
OBJECTS := $(SOURCES:%.c=$(BUILD)/%.o)
DEPS    := $(OBJECTS:.o=.d)

# ---- OpenOCD (ST-Link v2 -> STM32F4) ---------------------------------------
OPENOCD       := openocd
OPENOCD_FLAGS := -f interface/stlink.cfg -f target/stm32f4x.cfg

# ---- Serial monitor (debug UART, USART1 PA9) -------------------------------
# Override on the command line if your adapter enumerates elsewhere, e.g.
#   make flashtio SERIAL=/dev/tty.usbserial-XXXX
TIO    := tio
SERIAL ?= /dev/tty.usbserial-A50285BI
BAUD   ?= 115200

# ---- Top-level targets -----------------------------------------------------
.PHONY: all bin hex size flash debug gdb tio flashtio clean distclean libopencm3 format format-check

all: $(BUILD)/$(TARGET).elf bin hex size

bin: $(BUILD)/$(TARGET).bin
hex: $(BUILD)/$(TARGET).hex

# ---- libopencm3 (built once into its source tree) --------------------------
$(OPENCM3_LIB):
	$(MAKE) -C $(OPENCM3_DIR) TARGETS=stm32/f4

libopencm3: $(OPENCM3_LIB)

# ---- Compile ---------------------------------------------------------------
$(BUILD)/%.o: %.c | $(OPENCM3_LIB)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# ---- Link ------------------------------------------------------------------
$(BUILD)/$(TARGET).elf: $(OBJECTS) $(LDSCRIPT)
	$(CC) $(LDFLAGS) $(OBJECTS) $(LDLIBS) -o $@

$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/%.hex: $(BUILD)/%.elf
	$(OBJCOPY) -O ihex $< $@

size: $(BUILD)/$(TARGET).elf
	$(SIZE) $<

# ---- Ground transmitter (separate ELF for the second Blackpill) ------------
# Bare-metal: reuses startup + clock/led/uart/nrf24/radio_proto, no FreeRTOS or
# flight tasks. Objects share the same CFLAGS so they reuse the FC build tree.
TX_TARGET  := lynx-tx
TX_OBJECTS := $(BUILD)/src/startup.o \
              $(BUILD)/src/drivers/clock/clock.o \
              $(BUILD)/src/drivers/led/led.o \
              $(BUILD)/src/drivers/uart/uart.o \
              $(BUILD)/src/drivers/nrf24/nrf24.o \
              $(BUILD)/src/proto/radio_proto.o \
              $(BUILD)/groundstation/main.o

.PHONY: tx flash-tx
tx: $(BUILD)/$(TX_TARGET).elf
$(BUILD)/$(TX_TARGET).elf: $(TX_OBJECTS) $(LDSCRIPT)
	$(CC) $(LDFLAGS) $(TX_OBJECTS) $(LDLIBS) -o $@
	$(SIZE) $@

# Flash the transmitter board. With two ST-Links attached, OpenOCD picks the
# first — flash one board at a time, or pass hla_serial to disambiguate.
flash-tx: $(BUILD)/$(TX_TARGET).elf
	$(OPENOCD) $(OPENOCD_FLAGS) -c "program $< verify reset exit"

# ---- Flash / debug ---------------------------------------------------------
flash: $(BUILD)/$(TARGET).elf
	$(OPENOCD) $(OPENOCD_FLAGS) -c "program $< verify reset exit"

debug:
	$(OPENOCD) $(OPENOCD_FLAGS)

# Open the serial monitor on the debug UART. Ctrl-T Q to quit; tio auto-reconnects
# when the port drops, so it survives a reflash without restarting. We already
# send CRLF, so no line-ending mapping is needed.
tio:
	$(TIO) -b $(BAUD) $(SERIAL)

# Flash, then attach tio. Because tio auto-reconnects, you can also leave it
# running and re-run `make flash` in another shell — no need to quit and relaunch.
flashtio: flash tio

# Attach GDB to a running `make debug` server.
gdb: $(BUILD)/$(TARGET).elf
	$(GDB) -ex "target extended-remote localhost:3333" $<

# ---- IDE index (clangd / cpptools) -----------------------------------------
CC_ABS := $(shell command -v $(CC))
.PHONY: compile-db
compile-db: compile_commands.json
compile_commands.json: $(SOURCES) Makefile
	@echo "Generating $@"
	@printf '[\n' > $@
	@first=1; for f in $(SOURCES); do \
	  [ $$first -eq 1 ] || printf ',\n' >> $@; first=0; \
	  printf '  {"directory": "%s", "file": "%s", "command": "%s %s -c %s"}' \
	    "$(CURDIR)" "$(CURDIR)/$$f" "$(CC_ABS)" "$(CFLAGS)" "$(CURDIR)/$$f" >> $@; \
	done
	@printf '\n]\n' >> $@

# ---- Formatting (clang-format, src/ only; third_party keeps upstream style) -
CLANG_FORMAT := clang-format
# All first-party C sources/headers, including the drivers/ and tasks/ subdirs.
FORMAT_FILES := $(wildcard $(SRC_DIR)/*.c)           $(wildcard $(SRC_DIR)/*.h) \
                $(wildcard $(SRC_DIR)/drivers/*.c)   $(wildcard $(SRC_DIR)/drivers/*.h) \
                $(wildcard $(SRC_DIR)/drivers/*/*.c) $(wildcard $(SRC_DIR)/drivers/*/*.h) \
                $(wildcard $(SRC_DIR)/tasks/*.c)     $(wildcard $(SRC_DIR)/tasks/*.h) \
                $(wildcard $(SRC_DIR)/tasks/*/*.c)   $(wildcard $(SRC_DIR)/tasks/*/*.h) \
                $(wildcard $(SRC_DIR)/proto/*.c)     $(wildcard $(SRC_DIR)/proto/*.h)

# Rewrite files in place to match .clang-format.
format:
	$(CLANG_FORMAT) -i $(FORMAT_FILES)

# Fail (non-zero exit) if anything is unformatted — for CI / pre-commit.
format-check:
	$(CLANG_FORMAT) --dry-run --Werror $(FORMAT_FILES)

# ---- Clean -----------------------------------------------------------------
clean:
	rm -rf $(BUILD)

# Also rebuild libopencm3 from scratch.
distclean: clean
	$(MAKE) -C $(OPENCM3_DIR) clean

-include $(DEPS)
