ifeq ($(strip $(DEVKITPRO)),)
$(error Set DEVKITPRO and DEVKITARM (install devkitPro))
endif

TARGET     := zombiearcade
APP_TITLE  := Zombie Arcade
APP_DESC   := Survive the undead horde
APP_AUTHOR := Foxyplays610
ICON       := assets/icon.png
BANNER_IMAGE := assets/banner.png
BANNERTOOL ?= bannertool
MAKEROM    ?= makerom

CC      := $(DEVKITARM)/bin/arm-none-eabi-gcc
ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS  := -g -Wall -O2 -std=gnu11 -mword-relocations -ffunction-sections $(ARCH) -D__3DS__ \
           -I$(DEVKITPRO)/libctru/include -I$(DEVKITPRO)/portlibs/3ds/include
LDFLAGS := -specs=3dsx.specs -g $(ARCH) \
           -L$(DEVKITPRO)/libctru/lib -L$(DEVKITPRO)/portlibs/3ds/lib
LIBS    := -lcitro2d -lcitro3d -lctru -lm

SRCS := $(wildcard source/*.c)
OBJS := $(SRCS:.c=.o)

all: $(TARGET).3dsx $(TARGET).cia

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) $(LIBS) -o $@

$(TARGET).smdh: assets/icon.png
	$(DEVKITPRO)/tools/bin/smdhtool --create "$(APP_TITLE)" "$(APP_DESC)" "$(APP_AUTHOR)" $(ICON) $@

$(TARGET).3dsx: $(TARGET).elf $(TARGET).smdh
	$(DEVKITPRO)/tools/bin/3dsxtool $< $@ --smdh=$(TARGET).smdh

build:
	mkdir -p build

$(TARGET).cia: $(TARGET).elf assets/icon.png $(BANNER_IMAGE) packaging/zombiearcade.rsf | build
	python3 - <<'PY'
import math, random, struct, wave
random.seed(23)
rate, duration = 11025, 0.72
with wave.open("build/banner_groan.wav", "wb") as wav:
    wav.setnchannels(1)
    wav.setsampwidth(2)
    wav.setframerate(rate)
    frames = bytearray()
    for i in range(int(rate * duration)):
        t = i / rate
        phase = 2 * math.pi * (116 * t - 24 * t * t / duration)
        envelope = min(1.0, t / 0.045) * min(1.0, (duration - t) / 0.16)
        rasp = random.random() * 2 - 1
        voice = (0.62 * math.sin(phase) + 0.23 * math.sin(2 * phase) + 0.38 * rasp)
        voice *= envelope * (0.72 + 0.28 * math.sin(2 * math.pi * 3 * t) ** 2)
        frames.extend(struct.pack("<h", max(-32768, min(32767, int(voice * 21000)))))
    wav.writeframes(frames)
PY
	$(BANNERTOOL) makebanner -i $(BANNER_IMAGE) -a build/banner_groan.wav -o build/banner.bnr
	$(BANNERTOOL) makesmdh -s "$(APP_TITLE)" -l "$(APP_DESC)" -p "$(APP_AUTHOR)" -i $(ICON) -o build/icon.icn
	$(MAKEROM) -f cia -o $@ -DAPP_ENCRYPTED=false -target t -exefslogo -elf $(TARGET).elf -rsf packaging/zombiearcade.rsf -icon build/icon.icn -banner build/banner.bnr

clean:
	rm -f $(OBJS) $(TARGET).elf $(TARGET).smdh $(TARGET).3dsx $(TARGET).cia
	rm -rf build

.PHONY: all clean
