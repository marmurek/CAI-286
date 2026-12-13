# PC build of the STC15-Gamebox firmware with an SDL2 front end.
# Run inside the toolchain container: ../scripts/emu-build.sh

CC        := gcc
BUILD     := build
TARGET    := $(BUILD)/konsolka-emu

FW_DIR    := ../firmware
# Hardware-specific modules are replaced by src/hal_*.c.
FW_SRCS   := $(filter-out $(FW_DIR)/src/Display_Drives.c $(FW_DIR)/src/Delay.c $(FW_DIR)/src/Eeprom.c,$(wildcard $(FW_DIR)/src/*.c))
EMU_SRCS  := $(wildcard src/*.c)

FW_OBJS   := $(patsubst $(FW_DIR)/src/%.c,$(BUILD)/fw/%.o,$(FW_SRCS))
EMU_OBJS  := $(patsubst src/%.c,$(BUILD)/emu/%.o,$(EMU_SRCS))

SDL_CFLAGS := $(shell pkg-config --cflags sdl2)
SDL_LIBS   := $(shell pkg-config --libs sdl2)

COMMON    := -O2 -g -fsigned-char
# Strict C11 keeps glibc from declaring 'uint', which typedef.h defines.
FW_CFLAGS := -std=c11 $(COMMON) -include include/pc_compat.h -I$(FW_DIR)/src -I$(FW_DIR)/include -Isrc \
             -Wno-main -Wno-unused-result
EMU_CFLAGS := -std=gnu11 $(COMMON) -Wall -Wextra -Isrc $(SDL_CFLAGS)

BOARD_JPG := assets/board.jpg
BOARD_BMP := $(BUILD)/board.bmp

.PHONY: all clean
all: $(TARGET) $(if $(wildcard $(BOARD_JPG)),$(BOARD_BMP))

$(TARGET): $(FW_OBJS) $(EMU_OBJS)
	$(CC) -o $@ $^ $(SDL_LIBS) -lm

$(BUILD)/fw/Main.o: $(FW_DIR)/src/Main.c $(wildcard $(FW_DIR)/src/*.h) include/pc_compat.h | $(BUILD)/fw
	$(CC) $(FW_CFLAGS) -Dmain=firmware_main -c $< -o $@

$(BUILD)/fw/%.o: $(FW_DIR)/src/%.c $(wildcard $(FW_DIR)/src/*.h) include/pc_compat.h | $(BUILD)/fw
	$(CC) $(FW_CFLAGS) -c $< -o $@

# The hal_* modules replace firmware modules and are built like firmware code.
$(BUILD)/emu/hal_%.o: src/hal_%.c $(wildcard $(FW_DIR)/src/*.h) src/emu.h include/pc_compat.h | $(BUILD)/emu
	$(CC) $(FW_CFLAGS) -Wall -c $< -o $@

$(BUILD)/emu/%.o: src/%.c $(wildcard src/*.h) include/pc_compat.h | $(BUILD)/emu
	$(CC) $(EMU_CFLAGS) -c $< -o $@

# SDL2 loads BMP natively; the photo is converted once at build time.
$(BOARD_BMP): $(BOARD_JPG) | $(BUILD)
	python3 -c "from PIL import Image; Image.open('$<').convert('RGB').save('$@')"

$(BUILD) $(BUILD)/fw $(BUILD)/emu:
	mkdir -p $@

clean:
	rm -rf $(BUILD)
