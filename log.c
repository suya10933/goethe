// log.c

#include <stdio.h>
#include <time.h>
#include <stdarg.h>

#include "log.h"

static time_t t_begin;

void init_log(void)
{
	t_begin = time(NULL);
}

void pinfo(const char *msg, ...)
{
	time_t t_now = time(NULL);
	long t_diff = (long)difftime(t_now, t_begin);

	va_list args;
	va_start(args, msg);

	fprintf(stdout, "[INFO] %02ld:%02ld:%02ld - ",
		t_diff / 3600, (t_diff % 3600) / 60,
		t_diff % 60);
	vfprintf(stdout, msg, args);
}

void pwarn(const char *msg, ...)
{
	time_t t_now = time(NULL);
	long t_diff = (long)difftime(t_now, t_begin);

	va_list args;
	va_start(args, msg);

	fprintf(stdout, "[WARN] %02ld:%02ld:%02ld - ",
		t_diff / 3600, (t_diff % 3600) / 60,
		t_diff % 60);
	vfprintf(stdout, msg, args);
}

void perro(const char *msg, ...)
{
	time_t t_now = time(NULL);
	long t_diff = (long)difftime(t_now, t_begin);

	va_list args;
	va_start(args, msg);

	fprintf(stderr, "[ERRO] %02ld:%02ld:%02ld - ",
		t_diff / 3600, (t_diff % 3600) / 60,
		t_diff % 60);
	vfprintf(stderr, msg, args);
}
