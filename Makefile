.DEFAULT_GOAL := all
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error Set DEVKITPRO to the devkitPro installation directory)
endif

DEVKITARM ?= $(DEVKITPRO)/devkitARM
APP_ICON := assets/ui/home-icon.png
include $(DEVKITARM)/3ds_rules

APP_TITLE := Poket Music
APP_VERSION := 0.1.8
APP_DESCRIPTION := Your music in your pocket. v$(APP_VERSION)
APP_AUTHOR := @andressdvx

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CXXFLAGS := $(ARCH) -std=c++17 -O2 -g -Wall -Wextra -mword-relocations \
            -ffunction-sections -fno-rtti -fno-exceptions -D__3DS__ -DPOKET_MUSIC_VERSION='"$(APP_VERSION)"' \
            -Iinclude -Isource -I$(CTRULIB)/include -isystem third_party/minimp3 -isystem third_party/stb \
            -isystem third_party/picojson
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -Wl,-Map,build/poket-music.map
LD := $(CXX)
SOURCES := $(sort $(shell find source -type f -name '*.cpp'))
OFILES := $(patsubst source/%.cpp,build/%.o,$(SOURCES)) build/stb_vorbis.o build/night_scene.o
LIBPATHS := -L$(CTRULIB)/lib
LIBS := -lcitro2d -lcitro3d -lctru -lm
_3DSXFLAGS := --smdh=poket-music.smdh

.PHONY: all clean
all: poket-music.3dsx

poket-music.3dsx: poket-music.elf poket-music.smdh
poket-music.elf: $(OFILES) Makefile

build/%.o: source/%.cpp Makefile | build
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

build/modules/library/library.o build/modules/metadata/cover.o build/storage/player_storage.o: CXXFLAGS += -D_POSIX_C_SOURCE=200809L
build/storage/player_storage.o: CXXFLAGS += -fexceptions

build/stb_vorbis.o: third_party/stb/stb_vorbis.c Makefile | build
	$(CC) $(ARCH) -std=c99 -O2 -mword-relocations -ffunction-sections \
		-DSTB_VORBIS_NO_PUSHDATA_API -c $< -o $@

build/night_scene.t3x: assets/ui/night-scene.png Makefile | build
	tex3ds -f rgb8 -z lz11 -o $@ $<

build/night_scene.o: build/night_scene.t3x
	bin2s -a 4 $< | $(CC) -x assembler-with-cpp -c -o $@ -

build:
	mkdir -p $@

clean:
	rm -rf build poket-music.elf poket-music.smdh poket-music.3dsx poket-music.lst

-include $(OFILES:.o=.d)
