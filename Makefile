.DEFAULT_GOAL := all
.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error Set DEVKITPRO to the devkitPro installation directory)
endif

DEVKITARM ?= $(DEVKITPRO)/devkitARM
include $(DEVKITARM)/3ds_rules

APP_TITLE := Poket Music
APP_DESCRIPTION := Your music in your pocket.
APP_AUTHOR := @andressdvx

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CXXFLAGS := $(ARCH) -std=c++17 -O2 -g -Wall -Wextra -mword-relocations \
            -ffunction-sections -fno-rtti -fno-exceptions -D__3DS__ \
            -Iinclude -I$(CTRULIB)/include -isystem third_party/minimp3 -isystem third_party/stb \
            -isystem third_party/picojson
LDFLAGS := -specs=3dsx.specs -g $(ARCH) -Wl,-Map,build/poket-music.map
LD := $(CXX)
OFILES := build/main.o build/player_ui.o build/audio_engine.o build/wav.o build/mp3.o build/vorbis.o \
          build/library.o build/library_service.o build/metadata.o build/cover.o build/library_view.o \
          build/playback.o build/player_storage.o build/state_writer.o build/playback_controller.o \
          build/stb_vorbis.o
LIBPATHS := -L$(CTRULIB)/lib
LIBS := -lcitro2d -lcitro3d -lctru -lm
_3DSXFLAGS := --smdh=poket-music.smdh

.PHONY: all clean
all: poket-music.3dsx

poket-music.3dsx: poket-music.elf poket-music.smdh
poket-music.elf: $(OFILES) Makefile

build/%.o: source/%.cpp Makefile | build
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

build/library.o build/cover.o build/player_storage.o: CXXFLAGS += -D_POSIX_C_SOURCE=200809L
build/player_storage.o: CXXFLAGS += -fexceptions

build/stb_vorbis.o: third_party/stb/stb_vorbis.c Makefile | build
	$(CC) $(ARCH) -std=c99 -O2 -mword-relocations -ffunction-sections \
		-DSTB_VORBIS_NO_PUSHDATA_API -c $< -o $@

build:
	mkdir -p $@

clean:
	rm -rf build poket-music.elf poket-music.smdh poket-music.3dsx poket-music.lst

-include $(OFILES:.o=.d)
