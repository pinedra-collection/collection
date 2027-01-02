#!/bin/bash
# Build just the CAB extractor, linked with libunshield and system zlib.
set -eu
cmake -S unshield -B unshield-arm -DCMAKE_SYSTEM_NAME=Linux \
    -DCMAKE_C_COMPILER=arm-linux-gnueabihf-gcc -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_STATIC=ON -DUSE_OUR_OWN_MD5=ON -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=TRUE \
    -DZLIB_LIBRARY=/usr/lib/arm-linux-gnueabihf/libz.so -DZLIB_INCLUDE_DIR=/usr/include
cmake --build unshield-arm --target unshield -j4
arm-linux-gnueabihf-strip -o "$1/unshield" unshield-arm/src/unshield
cp unshield/LICENSE "$1/unshield-LICENSE"
sed '/^#include/,$d' unshield/lib/md5/md5c.c > "$1/unshield-MD5-notice"
sed -n '1,/^ \*\//p' unshield/lib/convert_utf/ConvertUTF.c > "$1/unshield-Unicode-notice"
