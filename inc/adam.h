// inc/adam.h

#ifndef ADAM_H
#define ADAM_H

#include "common.h"

struct adam {
	double lr, b1, b2, eps;
	unsigned long t;
	double m[NP], v[NP];
};

void adam_init(struct adam *a);
void adam_step(struct adam *a, double *p, double *g);
void adam_reset_moment(struct adam *a);

#endif
