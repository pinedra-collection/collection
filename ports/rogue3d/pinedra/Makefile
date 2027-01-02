CC = arm-linux-gnueabihf-gcc
CFLAGS = -DPINEDRA -std=gnu11 -fsigned-char -fshort-wchar -fms-extensions -fno-strict-aliasing -fwrapv -ffunction-sections -fdata-sections -Wno-builtin-declaration-mismatch -Wno-incompatible-pointer-types -O2 -g1 -I/rt/include -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -Iinclude -D__cdecl= -D__stdcall= -D__fastcall= -D__thiscall= -D__int64='long long' -D__int32=int -D__int16=short -D__int8=char -D__forceinline=inline -fno-pie -include pinedra/abi.h
HAL = $(wildcard src/HAL/hal_*.c)
SRC = $(shell find src/RoguePC -name '*.c') src/shared_data.c $(wildcard src/stream/*.c) $(wildcard src/musyx/*.c) $(filter-out %_window.c %_d3d.c %_directdraw.c %_glide.c %_glide_texture.c,$(HAL)) $(wildcard src/HAL/*_data.c)
SKIP = %/stream_player.c %/app.c %/salXAudio2.c %/xaudio_out.c %/SongMgr.c %/FettMain.c %/fett.c %/controller.c %/rogue_joystick.c %/rogue_mouse.c %/rogue_keyboard.c
OBJ = $(patsubst %.c,build/%.o,$(filter-out $(SKIP),$(sort $(SRC))))
CXX = arm-linux-gnueabihf-g++
CXXFLAGS = -std=gnu++2a -O3 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -fno-pie -I/rt/include -I/rt/sdl2/include/SDL2 -ffunction-sections -fdata-sections
all: build/rs3d
build/pinedra/%.o: pinedra/%.cpp $(wildcard pinedra/*.h)
	@mkdir -p $(@D)
	@$(CXX) $(CXXFLAGS) -c $< -o $@
build/%.o: %.c pinedra/abi.h pinedra/video.h include/rs3d_decls.h include/rs3d_types.h
	@mkdir -p $(@D)
	@$(CC) $(CFLAGS) -c $< -o $@
build/rs3d: build/pinedra/window.o
build/rs3d: build/pinedra/display.o build/pinedra/options.o build/pinedra/draw.o build/pinedra/metrics.o build/pinedra/game.o build/pinedra/mix.o build/pinedra/host.o build/pinedra/platform.o $(OBJ)
	@$(CXX) -static-libstdc++ -static-libgcc -no-pie -Wl,--no-wchar-size-warning,--gc-sections,-Map=$@.map -o $@ $^ -L/rt/lib -Wl,-rpath-link,/rt/lib -lSDL2_image -lSDL2 -lGL -lm -pthread -latomic -ldl
build/sound-test: build/pinedra/tests/sound.o build/pinedra/tests/mix_test.o build/pinedra/mix.o build/pinedra/host.o $(OBJ)
	@$(CXX) -static-libstdc++ -static-libgcc -no-pie -Wl,--no-wchar-size-warning,--gc-sections,--wrap=hwInitSamplePlayback -o $@ $^ -lm
