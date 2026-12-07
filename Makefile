# Wolfenstein 3D (Intenseflow/Wolf4SDL) for the GameCube. Build with ./build.sh
ifeq ($(strip $(DEVKITPPC)),)
$(error "DEVKITPPC not set; use ./build.sh")
endif
include $(DEVKITPRO)/libogc2/gamecube_rules

GAME   ?= wolf3d
ifeq ($(filter $(GAME),wolf3d spear),)
$(error "GAME must be wolf3d or spear")
endif
TARGET := $(GAME)
BUILD  := build/$(GAME)
ENGINE := wolf4sdl/src
PORT   := $(DEVKITPRO)/libogc2/gamecube

NAMES  := datadir id_ca id_in id_pm id_sd id_us_1 id_vh id_vl layouts_gen signon states \
          wl_act1 wl_act2 wl_agent wl_debug wl_draw wl_game wl_inter wl_main wl_menu wl_play wl_state wl_text
SRCS   := $(addprefix $(ENGINE)/,$(addsuffix .cpp,$(NAMES))) src/opl/dbopl.c $(wildcard src/*.c src/*.cpp)
OBJS   := $(addprefix $(BUILD)/,$(addsuffix .o,$(basename $(SRCS))))

DEFS   := -DGAMECUBE_PORT=1 -DGAME_DIR='"/apps/$(GAME)"' -DARTSEXTERN -DDEMOSEXTERN -DPLAYDEMOLIKEORIGINAL \
          -DPROJECT_NAME='"Intenseflow"' -DPROJECT_VERSION='"GC"' -DPROJECT_STRING='"Intenseflow GC"' \
          -DPROJECT_LOWERNAME='"intenseflow"'
FLAGS  := -MMD -MP -g -O2 -Wall -fsigned-char $(MACHDEP) -I$(PORT)/include -I$(PORT)/include/SDL2 -I$(LIBOGC_INC) \
          -I$(ENGINE) -I$(ENGINE)/opl3 -Isrc -Isrc/compat $(DEFS) -D_REENTRANT -DSDL_MAIN_HANDLED
CFLAGS   := $(FLAGS) -std=gnu99
CXXFLAGS := $(FLAGS)
LDFLAGS  := -g $(MACHDEP) -Wl,-Map,$(TARGET).map
LIBS     := -L$(PORT)/lib -L$(DEVKITPRO)/portlibs/ppc/lib -L$(LIBOGC_LIB) \
            -lSDL2_mixer -lSDL2 -lvorbisidec -logg -lxmp-lite \
            -lpthread -lopengx -lfat -laesnd -logc -lm

all: $(TARGET).dol
# wl_main.cpp defines main(); src/gc_main.c is the real entry point
$(BUILD)/$(ENGINE)/wl_main.o: CXXFLAGS += -Dmain=wolf_main
# the inner loops: renderer, screen conversion, sound chip
$(BUILD)/$(ENGINE)/wl_draw.o: CXXFLAGS += -O3
$(BUILD)/src/gc_video.o $(BUILD)/src/opl/dbopl.o: CFLAGS += -O3
$(BUILD)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(TARGET).elf: $(OBJS)
	$(CXX) $(OBJS) $(LDFLAGS) $(LIBS) -o $@
-include $(OBJS:.o=.d)
clean:
	rm -rf build *.elf *.dol *.map
