// units.c

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <errno.h>
#include <string.h>

#include "common.h"
#include "units.h"

static double lim(double d)
	{ return U_LIM * tanh(d / U_LIM); }
static double dlim(double d)
	{ double t = tanh(d / U_LIM); return 1.0 - t * t; }

/* unit delay begin */

struct unit_delay {
	struct unit base;
	unsigned int mask, point, gpoint;
	double *gmem;
	double mem[];
};

static void delay_forward(struct unit *u, unsigned int t,
	double *in, double *out)
{
	(void)t;
	struct unit_delay *d = (struct unit_delay *)u;
	d->mem[d->point] = lim(in[0]);
	d->point = (d->point + 1) & d->mask;
	out[0] = d->mem[d->point];
}

static void delay_backward(struct unit *u, unsigned int t,
	double *in, double *out, double *dout, double *din)
{
	(void)t; (void)out;
	struct unit_delay *d = (struct unit_delay *)u;
	d->gmem[d->gpoint] = dout[0];
	d->gpoint = (d->gpoint + 1) & d->mask;
	din[0] += dlim(in[0]) * d->gmem[d->gpoint];
}

static void delay_reset(struct unit *u)
{
	struct unit_delay *d = (struct unit_delay *)u;
	memset(d->mem, 0, (d->mask + 1) * sizeof(d->mem[0]));
	d->point = 0;
}

static void delay_backward_begin(struct unit *u)
{
	struct unit_delay *d = (struct unit_delay *)u;
	memset(d->gmem, 0, (d->mask + 1) * sizeof(d->gmem[0]));
	d->gpoint = 0;
}

static void delay_destroy(struct unit *u)
{
	struct unit_delay *d = (struct unit_delay *)u;
	free(d);
}

static struct unit_ops delay_ops = {
	.ni = U_DELAY_NI,
	.no = U_DELAY_NO,
	.forward = delay_forward,
	.backward = delay_backward,
	.reset = delay_reset,
	.backward_begin = delay_backward_begin,
	.destroy = delay_destroy,
};

struct unit *unit_delay_create(unsigned int k)
{
	unsigned int size = 1u << k;
	struct unit_delay *d
		= calloc(1, sizeof(*d) + 2 * size * sizeof(d->mem[0]));
	if (!d)
		return NULL;
	d->base.ops = &delay_ops;
	d->mask = size - 1;
	d->gmem = d->mem + size;
	return &d->base;
}

/* unit delay end */

/* unit tanh begin */

struct unit_tanh {
	struct unit base;
};

static void tanh_forward(struct unit *u, unsigned int t,
	double *in, double *out)
{
	(void)u; (void)t;
	out[0] = tanh(in[0]);
}

static void tanh_backward(struct unit *u, unsigned int t,
	double *in, double *out, double *dout, double *din)
{
	(void)t; (void)in; (void)u;
	din[0] += dout[0] * (1.0 - out[0] * out[0]);
}

static void tanh_destroy(struct unit *u)
{
	free((struct unit_tanh *)u);
}

static struct unit_ops tanh_ops = {
	.ni = U_TANH_NI,
	.no = U_TANH_NO,
	.forward = tanh_forward,
	.backward = tanh_backward,
	.reset = NULL,
	.backward_begin = NULL,
	.destroy = tanh_destroy,
};

struct unit *unit_tanh_create(void)
{
	struct unit_tanh *t =
		calloc(1, sizeof(*t));
	if (!t)
		return NULL;
	t->base.ops = &tanh_ops;
	return &t->base;
}

/* unit tanh end */

/* unit mul begin */

struct unit_mul {
	struct unit base;
};

static void mul_forward(struct unit *u, unsigned int t,
	double *in, double *out)
{
	(void)u; (void)t;
	out[0] = lim(in[0]) * lim(in[1]);
}

static void mul_backward(struct unit *u, unsigned int t,
	double *in, double *out, double *dout, double *din)
{
	(void)t; (void)out; (void)u;
	din[0] += dout[0] * dlim(in[0]) * lim(in[1]);
	din[1] += dout[0] * lim(in[0]) * dlim(in[1]);
}

static void mul_destroy(struct unit *u)
{
	free((struct unit_mul *)u);
}

static struct unit_ops mul_ops = {
	.ni = U_MUL_NI,
	.no = U_MUL_NO,
	.forward = mul_forward,
	.backward = mul_backward,
	.reset = NULL,
	.backward_begin = NULL,
	.destroy = mul_destroy,
};

struct unit *unit_mul_create(void)
{
	struct unit_mul *m =
		calloc(1, sizeof(*m));
	if (!m)
		return NULL;
	m->base.ops = &mul_ops;
	return &m->base;
}

/* unit mul end */

/* unit const begin */

struct unit_const {
	struct unit base;
};

static void const_forward(struct unit *u, unsigned int t,
	double *in, double *out)
{
	(void)u; (void)t; (void)in;
	out[0] = 1;
}

static void const_destroy(struct unit *u)
{
	free((struct unit_const *)u);
}

static struct unit_ops const_ops = {
	.ni = U_CONST_NI,
	.no = U_CONST_NO,
	.forward = const_forward,
	.backward = NULL,
	.reset = NULL,
	.backward_begin = NULL,
	.destroy = const_destroy,
};

struct unit *unit_const_create(void)
{
	struct unit_const *c =
		calloc(1, sizeof(*c));
	if (!c)
		return NULL;
	c->base.ops = &const_ops;
	return &c->base;
}

/* unit const end */
