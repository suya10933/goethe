// adam.c

#include <stdio.h>
#include <math.h>
#include <string.h>

#include "common.h"
#include "adam.h"

void adam_init(struct adam *a)
{
	a->lr = LR_INIT;
	a->b1 = 0.9;
	a->b2 = 0.999;
	a->eps = 1e-8;
}

void adam_step(struct adam *a, double *p, double *g)
{
	a->t++;
	double c1 = 1 - pow(a->b1, a->t), c2 = 1 - pow(a->b2 , a->t);
	for (unsigned int i = 0; i < NP; ++i) {
		a->m[i] = a->b1 * a->m[i] + (1 - a->b1) * g[i];
		a->v[i] = a->b2 * a->v[i] + (1 - a->b2) * g[i] * g[i];
		p[i] -= a->lr * (a->m[i] / c1) / (sqrt(a->v[i] / c2) + a->eps);
	}
}

void adam_reset_moment(struct adam *a)
{
	memset(a->m, 0, sizeof(a->m));
	memset(a->v, 0, sizeof(a->v));
	a->t = 0;
}
