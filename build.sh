#!/bin/sh
# Builds dist/RERev.Untouchable.asi (x86, MinGW); prints its SHA-256.
set -eu
cd "$(dirname "$0")"
mkdir -p build/obj dist

# Hangul used by the panel (ImGui ranges: first, last, ..., 0).
python3 - <<'PY'
from pathlib import Path
glyphs = sorted({ord(c) for f in Path('src').iterdir() for c in f.read_text(encoding='utf-8') if ord(c) > 0x7f})
Path('build/ko_glyphs.h').write_text('static const ImWchar kKoGlyphs[] = {0x20, 0x7e, ' + ''.join(f'{g:#x}, {g:#x}, ' for g in glyphs) + '0};\n')
PY

mini=vendor/minhook
imgui=vendor/imgui
objects=
for source in $mini/src/buffer.c $mini/src/hook.c $mini/src/trampoline.c $mini/src/hde/hde32.c; do
    object=build/obj/$(basename "$source" .c).o
    i686-w64-mingw32-gcc -O2 -I$mini/include -c "$source" -o "$object"
    objects="$objects $object"
done
# shellcheck disable=SC2086
i686-w64-mingw32-g++ -std=c++17 -O2 -Wall -Wextra -mstackrealign -msse2 -mfpmath=sse \
    -shared -static -s -Wl,--no-insert-timestamp -ffile-prefix-map="$PWD"=. \
    -I$imgui -I$imgui/backends -I$mini/include -Ibuild \
    -o dist/RERev.Untouchable.asi src/untouchable.cpp src/settings.cpp src/overlay.cpp \
    $imgui/imgui.cpp $imgui/imgui_draw.cpp $imgui/imgui_tables.cpp $imgui/imgui_widgets.cpp \
    $imgui/backends/imgui_impl_dx9.cpp $imgui/backends/imgui_impl_win32.cpp $objects \
    -ld3d9 -ldinput8 -ldxguid -ldwmapi -limm32 -lgdi32 -ladvapi32
cp RERev.Untouchable.ini dist/
shasum -a 256 dist/RERev.Untouchable.asi
