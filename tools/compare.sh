#!/bin/sh
# compare.sh PROGRAM [ARGS...]: one FLTK program side by side, built against
# the system's real X11 and against motif-on-qt (both from fltk/, same
# configure options), on the same Xvfb. PROGRAM is a path inside the FLTK
# tree, e.g. test/buttons, test/tree, fluid/fluid.
#
# Needs Xvfb, ImageMagick (import, convert) and the system X11 development
# files; the fltk-made-qt build in ./build (cmake -B build && cmake --build build).
# Writes compare/NAME-real.png, NAME-qt.png and NAME-both.png.
# WAIT (seconds before the shot, default 3) and STEPS (shell commands run
# against the display before the shot, separated by spaces, "_" for a
# space inside one, e.g. STEPS="xdotool_key_alt+f") adjust it.
set -e
top=$(cd "$(dirname "$0")/.." && pwd)
prog=$1; shift
name=$(basename "$prog")
ours=$top/build/fltk-src
real=$top/build-real/fltk-src
out=$top/compare
mkdir -p "$out"

[ -x "$ours/$prog" ] || { echo "build fltk-made-qt first (cmake --build build)" >&2; exit 1; }

# the same FLTK against the real X11, built once
if [ ! -x "$real/$prog" ]; then
  mkdir -p "$top/build-real"
  cmake -DSRC="$top/fltk" -DDST="$real" -P "$top/cmake/copy-autotools-tree.cmake"
  (cd "$real" && ./configure --disable-xft --disable-xinerama --disable-xdbe --disable-xfixes \
     --disable-xcursor --disable-xrender --disable-gl --enable-localjpeg --enable-localpng \
     --enable-localzlib > ../configure.log && make -j"$(nproc)" > ../build.log)
fi

disp=:46
for k in real qt; do
  if [ $k = real ]; then dir=$real; else dir=$ours; fi
  Xvfb $disp -screen 0 1024x768x24 -nolisten tcp > /dev/null 2>&1 & xp=$!
  sleep 1
  mkdir -p "$out/home-$k"
  (cd "$dir/$(dirname "$prog")" && HOME="$out/home-$k" DISPLAY=$disp QT_QPA_PLATFORM=xcb \
     "./$name" "$@" > "$out/$name-$k.log" 2>&1) & pp=$!
  sleep "${WAIT:-3}"
  for s in $STEPS; do DISPLAY=$disp sh -c "$(echo "$s" | tr '_' ' ')"; sleep 1; done
  DISPLAY=$disp import -window root "$out/$name-$k.png"
  convert "$out/$name-$k.png" -trim +repage "$out/$name-$k.png"
  pkill -f "^\./$name( |$)" 2> /dev/null || true
  kill $pp 2> /dev/null || true
  sleep 0.5
  kill $xp; wait 2> /dev/null || true
done
convert "$out/$name-real.png" "$out/$name-qt.png" -background gray +append "$out/$name-both.png"
echo "$out/$name-both.png"
