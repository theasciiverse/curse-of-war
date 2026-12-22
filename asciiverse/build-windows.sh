#!/bin/sh
# Windows (MSYS2, CC set): the curses edition, curseofwar.exe, against
# PDCurses in the console (asciiverse/win-pdcurses.sh), linked statically.
# The game's own sources are unchanged: asciiverse/win/cow-win.h (included
# first) gives them the Unix timer signal, raw key input and sockets they
# use, over the Windows console, curses and Winsock; asciiverse/win/ holds
# stand-ins for the socket headers.
set -eu
cd "$(dirname "$0")/.."
sh asciiverse/win-pdcurses.sh
pdc=$(cygpath -m "$PWD/build/pdcurses"); aw=$(cygpath -m "$PWD/asciiverse")
rm -f curseofwar.exe
"${CC:-cc}" -std=gnu11 -O2 -DPDC_WIDE -DPDC_FORCE_UTF8 -I"$pdc" -I"$aw/win" \
  -include "$aw/win-compat.h" -include "$aw/win/cow-win.h" -o curseofwar.exe \
  grid.c state.c king.c network.c client.c server.c output-common.c path.c \
  main-common.c output.c main.c "$pdc/pdcurses.a" -static -s -lm -lws2_32 -lwinmm
echo "built curseofwar.exe"
