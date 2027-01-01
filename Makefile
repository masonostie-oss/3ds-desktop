# 3DS Desktop. With devkitARM, libctru 2.7.1 or newer, citro2d, citro3d and 3ds-zlib:  make
# The PC test needs none of that: tools/pc-test/test.sh
# OW_FONTS=/path/to/Ostie-Works-Library/Fonts make    builds with the Ostie Works fonts
ifeq ($(strip $(DEVKITARM)),)
$(error "Set DEVKITARM first. See README.md")
endif
TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

NAME    := 3ds-desktop
BUILD   := build/3ds
APP_TITLE       := 3DS Desktop
APP_DESCRIPTION := A small computer on two screens
APP_AUTHOR      := Ostie Works
APP_ICON        := $(CURDIR)/assets/icon.png

ARCH   := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS := -std=gnu11 -g -O2 -Wall -Wextra -Wno-missing-field-initializers -Wno-format-truncation -Wno-stringop-truncation -mword-relocations \
          -ffunction-sections -fdata-sections $(ARCH) -D__3DS__ -Icore -I$(BUILD)/gen -I$(CTRULIB)/include -I$(PORTLIBS)/include
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -Wl,--gc-sections -Wl,-Map,$(BUILD)/$(NAME).map -L$(CTRULIB)/lib -L$(PORTLIBS)/lib
LIBS   := -lcitro2d -lcitro3d -lctru -lz -lm

SRC := $(wildcard core/*.c apps/*.c plat/3ds/*.c)
OBJ := $(SRC:%.c=$(BUILD)/%.o)
OUT := build/$(NAME)

all: $(OUT).3dsx
$(OUT).3dsx: $(OUT).elf $(OUT).smdh
	3dsxtool $< $@ --smdh=$(OUT).smdh
	@echo built $@
$(OUT).smdh: $(APP_ICON)
	smdhtool --create "$(APP_TITLE)" "$(APP_DESCRIPTION)" "$(APP_AUTHOR)" $< $@
$(OUT).elf: $(OBJ)
	$(CC) $(LDFLAGS) $^ $(LIBS) -o $@
$(BUILD)/gen/art.h: tools/pack.py $(wildcard mockups/src/*)
	@mkdir -p $(@D)
	[ -f $@ ] && [ -z "$$(find $^ -newer $@)" ] || python3 tools/pack.py $(@D)
$(BUILD)/%.o: %.c $(BUILD)/gen/art.h $(wildcard core/*.h plat/3ds/*.h assets/*.h)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@
clean:
	rm -rf $(BUILD) $(OUT).elf $(OUT).smdh $(OUT).3dsx
.PHONY: all clean
