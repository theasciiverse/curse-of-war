# Asciiverse changes to Curse of War

Upstream: Alexey Nikolaev's Curse of War 1.3.0 (GPL-3.0-or-later). The
game's sources are unchanged; everything ours is packaging.

- `.github/workflows/release.yml`: builds the curses edition for the
  Asciiverse catalog on a tag: static Linux (Alpine, x86-64 and ARM64),
  macOS (Intel and Apple silicon, the system's ncurses; both on the Intel
  runner since v1.3.0-2, as the arm64 runners were often not available),
  and since v1.3.0-2 Windows (x64 and ARM64).
- README.md: how to play it with av, at the top; the original README is
  unchanged.

## Windows (since v1.3.0-2)

`curse-of-war-<target>.zip` (`x86_64-pc-windows-gnu`,
`aarch64-pc-windows-gnu`) with `curseofwar.exe`: built in MSYS2 with clang
by `asciiverse/build-windows.sh`, against PDCurses 3.9
(`asciiverse/win-pdcurses.sh`, pinned by its commit), which draws in the
Windows console, linked statically.

The curses edition runs on Unix signals and raw terminal input, which a
Windows console does not have. `asciiverse/win/cow-win.h`, included before
every source file, gives the game the same on Windows, so its code stays
as it is:

- the 10 ms game clock: `setitimer()` keeps the interval and
  `sigaction(SIGALRM)` the handler; `pause()` sleeps until the next tick
  (1 ms timer steps) and calls the handler, as the signal did;
- keys: `fread()` on standard input takes keys from curses' `getch()` in
  no-delay mode (which `fcntl(0, F_SETFL, O_NONBLOCK)` turns on), the
  arrow keys as the `ESC [ A`..`D` sequences a Unix terminal sends, which
  the game reads as before; a console resize goes to PDCurses;
- multiplayer: Winsock, started before `main()`, with `close()` and
  `fcntl(O_NONBLOCK)` on a socket done the Winsock way; `asciiverse/win/`
  holds the socket headers' stand-ins.

`asciiverse/win-compat.h` covers the rest of what MinGW's C library lacks.
