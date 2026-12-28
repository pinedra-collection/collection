# Noiz2sa with SDL2, for Linux: make SRC=<patched Noiz2sa> OUT=<build folder>
# The PC's build by default; build.sh passes the ARM compiler and the Pinedra runtime.
CC      ?= gcc
CXX     ?= g++
ARCH    ?=
SDL_CFLAGS ?= $(shell pkg-config --cflags sdl2 SDL2_mixer)
SDL_LIBS   ?= $(shell pkg-config --libs sdl2 SDL2_mixer)
# signed chars as on the PC the game was written for; C++98 for BulletML (auto_ptr)
FLAGS    = -O2 $(ARCH) -fsigned-char -w $(SDL_CFLAGS)
CFLAGS   = $(FLAGS) -std=gnu99 $(EXTRA_CFLAGS)
# cstring, cstdlib, cstdio: BulletML uses them without the includes
CXXFLAGS = $(FLAGS) -std=gnu++98 -include cstring -include cstdlib -include cstdio -I$(SRC)/src/bulletml

GAME = noiz2sa ship shot frag bonus attractmanager background letterrender screen clrtbl vector degutil rand \
       soundmanager foe foecommand barragemanager
BULLET = bulletmlparser-tinyxml bulletmlparser bulletmltree calc formula-variables bulletmlrunner bulletmlrunnerimpl
XML  = tinyxml tinyxmlparser tinyxmlerror
OBJS = $(GAME:%=$(OUT)/%.o) $(BULLET:%=$(OUT)/bml_%.o) $(XML:%=$(OUT)/xml_%.o) $(EXTRA_OBJS)

$(OUT)/noiz2sa: $(OBJS)
	$(CXX) $(ARCH) -o $@ $(OBJS) $(LDFLAGS) $(SDL_LIBS) -lm

$(OUT)/%.o: $(SRC)/src/%.c | $(OUT)
	$(CC) $(CFLAGS) -c -o $@ $<
$(OUT)/%.o: $(SRC)/src/%.cc | $(OUT)
	$(CXX) $(CXXFLAGS) -c -o $@ $<
$(OUT)/bml_%.o: $(SRC)/src/bulletml/%.cpp | $(OUT)
	$(CXX) $(CXXFLAGS) -I$(SRC)/src/bulletml -c -o $@ $<
$(OUT)/xml_%.o: $(SRC)/src/bulletml/tinyxml/%.cpp | $(OUT)
	$(CXX) $(CXXFLAGS) -c -o $@ $<
$(OUT):
	mkdir -p $@
