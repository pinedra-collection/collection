#!/bin/bash
set -euo pipefail
src=$1
SDK=/w/runtime
export CC=arm-linux-gnueabihf-gcc
flags="-fsigned-char -fno-strict-aliasing -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -fcommon"
for dep in lua-5.1.4 luasocket-2.0.2 enet-1.2.5; do
  tar xzf "libs/src/$dep.tar.gz"
done
tar xjf libs/src/openal-soft-1.14.tar.bz2 openal-soft-1.14/include
lua=$PWD/lua-5.1.4/src
sock=$PWD/luasocket-2.0.2/src
enet=$PWD/enet-1.2.5
make -C "$lua" -j6 liblua.a CC="$CC" AR="arm-linux-gnueabihf-ar rcu" RANLIB=arm-linux-gnueabihf-ranlib CFLAGS="$flags -DLUA_USE_POSIX"
( cd "$sock"
  "$CC" $flags -I"$lua" -c auxiliar.c buffer.c except.c inet.c io.c luasocket.c mime.c options.c select.c tcp.c timeout.c udp.c usocket.c
  arm-linux-gnueabihf-ar rcs libsocket.a *.o )
( cd "$enet"
  "$CC" $flags -Iinclude -DHAS_SOCKLEN_T=1 -DHAS_FCNTL=1 -DHAS_POLL=1 -DHAS_INET_PTON=1 -DHAS_INET_NTOP=1 -c callbacks.c host.c list.c packet.c peer.c protocol.c unix.c
  arm-linux-gnueabihf-ar rcs libenet.a *.o )
# Use the SDK's SDL and GL runtime. Declare the GLU subset used by GL1.
cat > glu-port.h <<'HEADER'
#include <SDL_opengl.h>
extern const GLubyte *gluErrorString(GLenum);
extern void gluOrtho2D(GLdouble,GLdouble,GLdouble,GLdouble);
extern GLint gluBuild2DMipmaps(GLenum,GLint,GLsizei,GLsizei,GLenum,GLenum,const void *);
HEADER
CFLAGS="$flags -g -std=gnu99 -I. -I$SDK/sdl2/include/SDL2 -I$PWD/openal-soft-1.14/include -I$lua -I$enet/include -idirafter $sock -include $PWD/glu-port.h -DGL=1 -DNET_ENET_2 -DBSP -DLUA_USE_APICHECK -DTEXTURE_PNG -DSOUND_SUPPORT -DSOUND_OPENAL"
LIB="$sock/libsocket.a $lua/liblua.a $enet/libenet.a -L$SDK/lib -Wl,-rpath-link,$SDK/lib -lSDL2 -lGL -lGLU -l:libopenal.so.1 -lpng16 -lz -lm -ldl -pthread"
make -C "$src" -j8 PROFILE=0 GL=1 SDL=2 CC="$CC" LUA=lua5.1 \
 CFLAGS="$CFLAGS" \
 LIB="$LIB"
pkg=$PWD/$src/package
mkdir -p "$pkg/licences"
bash /port/unshield.sh "$pkg"
arm-linux-gnueabihf-strip -o "$pkg/projectx" "$src/projectx"
cp -r "$src/scripts" /port/{VERSION,run.sh} "$pkg/"
cp "$src/LICENSE" "$pkg/licences/ForsakenX.txt"
cp "$lua/../COPYRIGHT" "$pkg/licences/Lua.txt"
cp "$sock/../LICENSE" "$pkg/licences/LuaSocket.txt"
cp "$enet/LICENSE" "$pkg/licences/ENet.txt"
for f in "$src"/lua_{common,config,games}.c; do
    sed -n '1,/^ \*\//p' "$f" > "$pkg/licences/$(basename "$f").txt"
done
( cd "$src"
  "$CC" $CFLAGS -Wl,--wrap=main,--wrap=SDL_GetKeyboardState,--wrap=SDL_GetKeyFromScancode,--wrap=SDL_JoystickGetAttached,--wrap=SDL_JoystickGetHat,--wrap=SDL_JoystickGetAxis,--wrap=SDL_JoystickGetButton -o ../controls-test /port/controls-test.c *.o $LIB )
