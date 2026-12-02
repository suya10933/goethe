// inc/units.h

#ifndef UNITS_H
#define UNITS_H

#include "common.h"

struct unit;

struct unit_ops {
	unsigned int ni, no;
	void (*forward)(struct unit *u, unsigned int t,
		double *in, double *out);
	void (*backward)(struct unit *u, unsigned int t,
		double *in, double *out, double *dout, double *din);
	void (*backward_begin)(struct unit *u);
	void (*reset)(struct unit *u);
	void (*destroy)(struct unit *u);
};

struct unit {
	struct unit_ops *ops;
};

struct unit *unit_delay_create(unsigned int k);
struct unit *unit_tanh_create(void);
struct unit *unit_mul_create(void);
struct unit *unit_const_create(void);

#endif
