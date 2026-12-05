#!/bin/sh
# Build CoFLink.exe (32-bit Windows, windowed app) the usual way, with MinGW-w64:
# the normal C library and program startup, and the official Windows headers
# (windows.h). 32-bit because steam_api.dll is 32-bit.
# dwmapi, uxtheme and winmm are normal imports here (COFLINK_STATIC_IMPORTS).
# Needs Ubuntu's gcc-mingw-w64-i686 and binutils-mingw-w64-i686.
# Reproducible: the same source gives the same file (no timestamps, no paths).
set -eu
cd "$(dirname "$0")"
OUT=build/mingw
mkdir -p "$OUT"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1767225600}" # 2026-01-01, fixed
export LC_ALL=C TZ=UTC

CC=i686-w64-mingw32-gcc
WINDRES=i686-w64-mingw32-windres

# icon, manifest (modern look, sharp text on high-DPI screens) and version info
$WINDRES -c 65001 --include-dir=res -O coff -i res/coflink.rc -o "$OUT/coflink_res.o"

CFLAGS="-std=c11 -O2 -Wall -Wextra -Wno-unused-parameter -DCOFLINK_SDK -DCOFLINK_STATIC_IMPORTS
  -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -fno-ident -ffile-prefix-map=$PWD=."
SRC="src/ui_win.c src/coflink.c src/lobbycode.c src/plat_win.c src/steam_win.c src/sha256.c"

# shellcheck disable=SC2086
$CC $CFLAGS -mwindows -static-libgcc -s \
    -Wl,--subsystem,windows:6.0 -Wl,--dynamicbase -Wl,--nxcompat -Wl,--no-insert-timestamp \
    -o "$OUT/CoFLink.exe" $SRC "$OUT/coflink_res.o" \
    -ldwmapi -luxtheme -lwinmm -lcomctl32 -lws2_32 -lshell32 -ladvapi32 -lgdi32 -luser32 -lkernel32
echo "built $OUT/CoFLink.exe"
sha256sum "$OUT/CoFLink.exe"
