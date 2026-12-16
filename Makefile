ifeq ($(strip $(DEVKITPRO)),)
$(error Set DEVKITPRO and DEVKITARM (install devkitPro))
endif

TARGET     := zombiearcade
APP_TITLE  := Zombie Arcade
APP_DESC   := Top-down arcade zombie shooter
APP_AUTHOR := You
ICON       := $(DEVKITPRO)/libctru/default_icon.png

CC      := $(DEVKITARM)/bin/arm-none-eabi-gcc
ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS  := -g -Wall -O2 -std=gnu11 -mword-relocations -ffunction-sections $(ARCH) -D__3DS__ \
           -I$(DEVKITPRO)/libctru/include -I$(DEVKITPRO)/portlibs/3ds/include
LDFLAGS := -specs=3dsx.specs -g $(ARCH) \
           -L$(DEVKITPRO)/libctru/lib -L$(DEVKITPRO)/portlibs/3ds/lib
LIBS    := -lcitro2d -lcitro3d -lctru -lm

SRCS := $(wildcard source/*.c)
OBJS := $(SRCS:.c=.o)

all: $(TARGET).3dsx

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) $(LIBS) -o $@

$(TARGET).smdh:
	$(DEVKITPRO)/tools/bin/smdhtool --create "$(APP_TITLE)" "$(APP_DESC)" "$(APP_AUTHOR)" $(ICON) $@

$(TARGET).3dsx: $(TARGET).elf $(TARGET).smdh
	$(DEVKITPRO)/tools/bin/3dsxtool $< $@ --smdh=$(TARGET).smdh

clean:
	rm -f $(OBJS) $(TARGET).elf $(TARGET).smdh $(TARGET).3dsx

.PHONY: all clean
