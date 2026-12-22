/* Asciiverse, Windows only: included before every source file (-include,
 * after asciiverse/win-compat.h). Curse of War runs on Unix signals and
 * raw terminal input; this gives it the same on Windows, so its own code is
 * unchanged:
 *
 * - The 10 ms game clock: setitimer(ITIMER_REAL) keeps the interval and
 *   sigaction(SIGALRM) the handler; pause() sleeps until the next tick and
 *   calls the handler, which is what the signal did.
 * - Keys: the game reads stdin a byte at a time (fread) without blocking.
 *   Here fread() on stdin takes bytes from curses' getch() in no-delay
 *   mode, the arrow keys as the escape sequences a Unix terminal sends
 *   (ESC [ A to D), which the game reads as before.
 * - Multiplayer: Winsock (started before main), with close() and
 *   fcntl(O_NONBLOCK) on a socket done the Winsock way. A socket is kept
 *   in an int, as on Unix; Windows socket handles fit.
 */
#ifndef AV_COW_WIN_H
#define AV_COW_WIN_H

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <errno.h>
#include <stdio.h>
#include <curses.h>

static void av_winsock_start(void) __attribute__((constructor));
static void av_winsock_start(void)
{
	WSADATA w;
	WSAStartup(MAKEWORD(2, 2), &w);
	timeBeginPeriod(1);	/* Sleep() in 1 ms steps, for the 10 ms clock */
}

/* signals: only SIGALRM's handler is kept */
#ifndef SIGALRM
#define SIGALRM 14
#endif
#define SA_RESTART 0
typedef int sigset_t;
struct sigaction {
	void (*sa_handler)(int);
	sigset_t sa_mask;
	int sa_flags;
};
static void (*av_alarm_handler)(int);
static inline int sigemptyset(sigset_t *s) { *s = 0; return 0; }
static inline int av_sigaction(int sig, const struct sigaction *n, struct sigaction *o)
{
	(void)o;
	if (sig == SIGALRM && n)
		av_alarm_handler = n->sa_handler;
	return 0;
}
#define sigaction(s, n, o) av_sigaction((s), (n), (o))

/* the interval timer, run by pause() */
#define ITIMER_REAL 0
struct itimerval {
	struct timeval it_interval;
	struct timeval it_value;
};
static ULONGLONG av_tick_ms = 10, av_next_tick;
static inline int setitimer(int which, const struct itimerval *it, struct itimerval *old)
{
	(void)which; (void)old;
	av_tick_ms = it->it_interval.tv_sec * 1000ULL + it->it_interval.tv_usec / 1000;
	if (av_tick_ms == 0)
		av_tick_ms = 1;
	av_next_tick = GetTickCount64() + it->it_value.tv_sec * 1000ULL
	               + it->it_value.tv_usec / 1000;
	return 0;
}
static inline int pause(void)
{
	ULONGLONG now = GetTickCount64();

	if (av_next_tick > now)
		Sleep((DWORD)(av_next_tick - now));
	av_next_tick += av_tick_ms;
	if (av_next_tick < GetTickCount64())	/* fell behind: start again */
		av_next_tick = GetTickCount64() + av_tick_ms;
	if (av_alarm_handler)
		av_alarm_handler(SIGALRM);
	errno = EINTR;
	return -1;
}

/* fcntl(): O_NONBLOCK on stdin is curses' no-delay mode, on a socket
 * Winsock's FIONBIO */
#ifndef O_NONBLOCK
#define O_NONBLOCK 04000
#endif
#define F_GETFL 3
#define F_SETFL 4
static int av_stdin_flags;
static inline int av_fcntl(int fd, int cmd, ...)
{
	va_list ap;
	int arg;

	if (cmd == F_GETFL)
		return fd == 0 ? av_stdin_flags : 0;
	va_start(ap, cmd);
	arg = va_arg(ap, int);
	va_end(ap);
	if (fd == 0) {
		av_stdin_flags = arg;
		if (stdscr)
			nodelay(stdscr, (arg & O_NONBLOCK) ? TRUE : FALSE);
		return 0;
	} else {
		u_long on = (arg & O_NONBLOCK) ? 1 : 0;
		return ioctlsocket((SOCKET)fd, FIONBIO, &on) == 0 ? 0 : -1;
	}
}
#define fcntl av_fcntl

static inline int av_close(int fd)
{
	if (closesocket((SOCKET)fd) == 0)
		return 0;
	return _close(fd);
}
#define close av_close

/* keys from curses, as a Unix terminal would send them */
static unsigned char av_keybuf[8];
static int av_keylen, av_keypos;
static inline size_t av_fread(void *buf, size_t size, size_t n, FILE *f)
{
	if (f != stdin || size != 1)
		return (fread)(buf, size, n, f);
	if (av_keypos >= av_keylen) {
		int c = getch();
		const char *seq = NULL;

		av_keylen = av_keypos = 0;
		switch (c) {
		case ERR: return 0;
		case KEY_UP: seq = "\033[A"; break;
		case KEY_DOWN: seq = "\033[B"; break;
		case KEY_RIGHT: seq = "\033[C"; break;
		case KEY_LEFT: seq = "\033[D"; break;
		case KEY_RESIZE: resize_term(0, 0); return 0;
		default:
			if (c < 0 || c > 255)
				return 0;	/* other function keys: nothing */
			av_keybuf[av_keylen++] = (unsigned char)c;
		}
		if (seq)
			while (*seq)
				av_keybuf[av_keylen++] = (unsigned char)*seq++;
	}
	if (n == 0)
		return 0;
	*(unsigned char *)buf = av_keybuf[av_keypos++];
	return 1;
}
#define fread av_fread

#endif
