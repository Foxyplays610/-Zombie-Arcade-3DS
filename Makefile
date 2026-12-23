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
TEX3DS    ?= $(DEVKITPRO)/tools/bin/tex3ds

CC      := $(DEVKITARM)/bin/arm-none-eabi-gcc
ARCH    := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS  := -g -Wall -O2 -std=gnu11 -mword-relocations -ffunction-sections $(ARCH) -D__3DS__ \
           -I$(DEVKITPRO)/libctru/include -I$(DEVKITPRO)/portlibs/3ds/include
LDFLAGS := -specs=3dsx.specs -g $(ARCH) \
           -L$(DEVKITPRO)/libctru/lib -L$(DEVKITPRO)/portlibs/3ds/lib
LIBS    := -lcitro2d -lcitro3d -lctru -lm

SRCS := $(wildcard source/*.c)
OBJS := $(SRCS:.c=.o) source/music_data.o

all: $(TARGET).3dsx $(TARGET).cia

source/main.o: source/menu_ui.h source/menu_render.h source/spitter_anim.h source/sprite_extra_texture.h source/sprite_extra_render.h source/dungeon_story.h source/josh_moves.h source/josh_combat.h source/combat_effects.h source/dungeon_map.h source/dungeon_render.h source/dungeon_cinematic.h source/forest_render.h source/forest_texture.h source/traveler_map.h source/traveler_map_render.h source/traveler_map_texture.h source/lore_catalog.h source/dirt_road_render.h source/dirt_road_texture.h source/route_map.h source/route_guide.h source/route_render.h source/travel_render.h source/boot_sequence.h source/boot_render.h source/outskirts_map.h source/hospital_render.h source/hospital_texture.h source/legacy_history.h source/legacy_render.h source/legacy_texture.h source/cathedral_map.h source/cathedral_ranks.h source/cathedral_render.h source/cathedral_texture.h source/divine_profiles.h source/divine_render.h source/divine_texture.h source/context_archive.h source/bestiary_record.h source/bestiary.h source/fusion_recipes.h source/fusion_logic.h source/fusion_render.h source/fusion_texture.h source/movement.h source/pixel_font.h source/pixel_font_texture.h source/art32.h source/art32_texture.h source/yard_texture.h source/ground_zero_texture.h source/weapon_texture.h source/weapon_render.h source/render_layers.h source/render_lighting.h source/render_atmosphere.h source/ground_zero_map.h source/ground_zero_render.h source/story_screens.h

source/sprite_extra_texture.h: tools/pack_sprite_extra.py tools/sprite_refresh.py tools/pack_art32.py | build
	python3 tools/pack_sprite_extra.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build

source/traveler_map_texture.h: tools/pack_traveler_map.py assets/traveler_map.png | build
	python3 tools/pack_traveler_map.py --tex3ds "$(TEX3DS)" --source assets/traveler_map.png --output $@ --build-dir build

source/hospital_texture.h: tools/sprite_refresh.py tools/pack_hospital.py tools/pack_yard.py tools/pack_art32.py | build
	python3 tools/pack_hospital.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build

source/divine_texture.h: tools/sprite_refresh.py tools/pack_divine.py assets/divine_atlas.png | build
	python3 tools/pack_divine.py --tex3ds "$(TEX3DS)" --source assets/divine_atlas.png --output $@ --build-dir build

source/pixel_font_texture.h: tools/pack_pixel_font.py tools/pack_art32.py | build
	python3 tools/pack_pixel_font.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build

source/weapon_texture.h: tools/sprite_refresh.py tools/pack_weapons.py tools/pack_art32.py assets/weapons.png | build
	python3 tools/pack_weapons.py --tex3ds "$(TEX3DS)" --source assets/weapons.png --output $@ --build-dir build

source/fusion_texture.h: tools/sprite_refresh.py tools/pack_fusion.py tools/pack_yard.py tools/pack_art32.py | build
	python3 tools/pack_fusion.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build

source/legacy_texture.h: tools/sprite_refresh.py assets/traveler_map_preview.zrgb tools/pack_dirt_road.py tools/pack_legacy.py tools/pack_hospital.py assets/legacy_history.json source/art32.h tools/pack_yard.py tools/pack_art32.py tools/pack_ground_zero.py tools/pack_cathedral.py | build
	python3 tools/pack_legacy.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build
source/cathedral_texture.h: tools/sprite_refresh.py tools/pack_cathedral.py tools/pack_yard.py tools/pack_art32.py | build
	python3 tools/pack_cathedral.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build
source/ground_zero_texture.h: tools/sprite_refresh.py tools/pack_ground_zero.py tools/pack_yard.py tools/pack_art32.py | build
	python3 tools/pack_ground_zero.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build

source/forest_texture.h: tools/sprite_refresh.py tools/pack_forest.py tools/pack_yard.py tools/pack_art32.py | build
	python3 tools/pack_forest.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build

source/dirt_road_texture.h: tools/sprite_refresh.py tools/pack_dirt_road.py tools/pack_yard.py tools/pack_art32.py | build
	python3 tools/pack_dirt_road.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build

source/yard_texture.h: tools/sprite_refresh.py tools/pack_yard.py tools/pack_art32.py | build
	python3 tools/pack_yard.py --tex3ds "$(TEX3DS)" --output $@ --build-dir build

source/art32_texture.h: tools/sprite_refresh.py source/art32.h tools/pack_art32.py | build
	python3 tools/pack_art32.py --tex3ds "$(TEX3DS)" --source source/art32.h --output $@ --build-dir build
source/audio.o: source/audio_assets.h source/music_assets.h

MUSIC_FILES := source/music_assets.h source/music_menu.pcm source/music_outskirts.pcm source/music_pause.pcm source/music_yard.pcm source/music_boot.pcm source/music_rush.pcm
$(MUSIC_FILES) &: tools/compose_music.py
	python3 tools/compose_music.py --output source/music_assets.h

source/music_data.o: source/music_data.S $(MUSIC_FILES)
	$(CC) $(ARCH) -c $< -o $@

source/audio_assets.h: tools/fetch_audio_assets.py $(wildcard assets/audio/*.wav)
	python3 tools/fetch_audio_assets.py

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
	python3 tools/make_banner_audio.py
	$(BANNERTOOL) makebanner -i $(BANNER_IMAGE) -a build/banner_groan.wav -o build/banner.bnr
	$(BANNERTOOL) makesmdh -s "$(APP_TITLE)" -l "$(APP_DESC)" -p "$(APP_AUTHOR)" -i $(ICON) -o build/icon.icn
	$(MAKEROM) -f cia -o $@ -DAPP_ENCRYPTED=false -target t -exefslogo -elf $(TARGET).elf -rsf packaging/zombiearcade.rsf -icon build/icon.icn -banner build/banner.bnr

clean:
	rm -f $(OBJS) $(TARGET).elf $(TARGET).smdh $(TARGET).3dsx $(TARGET).cia
	rm -rf build
	rm -f source/sprite_extra_texture.h source/forest_texture.h source/traveler_map_texture.h source/dirt_road_texture.h source/hospital_texture.h source/legacy_texture.h source/cathedral_texture.h source/divine_texture.h source/fusion_texture.h source/pixel_font_texture.h source/audio_assets.h source/art32_texture.h source/yard_texture.h source/ground_zero_texture.h source/weapon_texture.h $(MUSIC_FILES)

.PHONY: all clean

