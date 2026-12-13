# SDCC build of the STC15-Gamebox firmware for STC15F2K60S2.
# Run inside the toolchain container: ../scripts/build.sh

CC       := sdcc
PACKIHX  := packihx

BUILD    := build
TARGET   := gamebox
SRCS     := $(wildcard src/*.c)
RELS     := $(patsubst src/%.c,$(BUILD)/%.rel,$(SRCS))

# Large model matches the Keil project (MemoryModel 2). 60 KiB flash
# (0xF000 minus the 8 bytes reserved at the top), 1792 bytes XRAM, 256 bytes IRAM.
MODEL    := --model-large
MEMORY   := --code-size 0xEFF8 --xram-size 0x0700 --iram-size 0x100
# Keil C51 treats plain char as signed; the game code relies on it (e.g. Check_Down() == -1).
CFLAGS   := -mmcs51 $(MODEL) --std-sdcc11 --fsigned-char --opt-code-speed -Iinclude -Isrc $(EXTRA_CFLAGS)
LDFLAGS  := -mmcs51 $(MODEL) $(MEMORY) --out-fmt-ihx

.PHONY: all clean size

all: $(BUILD)/$(TARGET).hex size

$(BUILD)/%.rel: src/%.c src/*.h include/*.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).ihx: $(RELS)
	$(CC) $(LDFLAGS) $(RELS) -o $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).ihx
	$(PACKIHX) $< > $@

$(BUILD):
	mkdir -p $@

size: $(BUILD)/$(TARGET).ihx
	@grep -E '^(Name|ROM/EPROM|EXTERNAL RAM|Stack starts|Other memory)' -A0 $(BUILD)/$(TARGET).mem || true
	@cat $(BUILD)/$(TARGET).mem | sed -n '1,40p' | grep -E 'ROM|EXTERNAL|Stack' || true

clean:
	rm -rf $(BUILD)
