// rand.c

#include <stdio.h>
#include <math.h>
#include <time.h>

#include "rand.h"

static unsigned long long s;

void init_rand(unsigned long long seed)
{
	s = seed;
	if (s == 0) s = time(NULL);
}

double urand(void)
{
	s ^= s << 13; s ^= s >> 7; s ^= s << 17;
	return (double)(s >> 11) * (1.0 / 9007199254740992.0);
}

double grand(void) {
    double u1 = urand(), u2 = urand();
    if (u1 < 1e-300) u1 = 1e-300;
    return sqrt(-2.0 * log(u1)) * cos(6.283185307179586 * u2);
}
