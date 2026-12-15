// bptt.c

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <assert.h>

#include "common.h"
#include "units.h"
#include "model.h"
#include "data.h"
#include "bptt.h"

struct model_state {
	double x[NSRC];
	double z[NDST];
	double y[NUO];
};

struct ctx {
	struct unit *u[NU];
	unsigned int in_off[NU], out_off[NU];
	struct model_state st[CHUNK_LEN + 1];
	double out[CHUNK_LEN], dout[CHUNK_LEN];
};

static double loss_nmse(struct ctx *c, struct data *d,
	unsigned int offset, unsigned int steps)
{
	double L = 0;
	double k = 1.0 / (steps * d->energy);
	for (unsigned int t = 0; t < steps; ++t) {
		double e = c->out[t] - d->wet[offset + t];
		L += e * e;
		c->dout[t] = 2 * e * k;
	}
	return L * k;
}

struct ctx *ctx_create(void)
{
	struct ctx *c = calloc(1, sizeof(*c));
	if (!c) return NULL;

	unsigned int n = 0, pin = 0, pout = 0;
	static unsigned int del_k[] = { DELAY_K };
	memset(c, 0, sizeof(*c));
	for (unsigned int i = 0; i < NU_DELAY; ++i)
		c->u[n++] = unit_delay_create(del_k[i]);
	for (unsigned int i = 0; i < NU_TANH; ++i)
		c->u[n++] = unit_tanh_create();
	for (unsigned int i = 0; i < NU_MUL; ++i)
		c->u[n++] = unit_mul_create();
	for (unsigned int i = 0; i < NU_CONST; ++i)
		c->u[n++] = unit_const_create();

	for (unsigned int i = 0; i < NU; ++i) {
		if (!c->u[i]) {
			ctx_destroy(c);
			return NULL;
		}
		c->in_off[i] = pin;
		pin += c->u[i]->ops->ni;
		c->out_off[i] = pout;
		pout += c->u[i]->ops->no;
	}
	assert(n == NU && pin == NUI && pout == NUO);

	ctx_reset(c);

	return c;;
}

void ctx_reset(struct ctx *c)
{
	for (int i = 0; i < NU; ++i)
		if (c->u[i]->ops->reset)
			c->u[i]->ops->reset(c->u[i]);
	memset(&c->st[0], 0, sizeof(c->st[0]));
}

void ctx_destroy(struct ctx *c)
{
	for (unsigned int i = 0; i < NU; ++i) {
		if (c->u[i] && c->u[i]->ops->destroy)
			c->u[i]->ops->destroy(c->u[i]);
		c->u[i] = NULL;
	}
	free(c);
}

static double model_step(struct model *m, struct ctx *c,
	struct model_state *prev, struct model_state *cur,
	double in, unsigned int t)
{
	memcpy(cur->x, prev->y, sizeof(prev->y));
	cur->x[SRC_TAP] = in;
	memcpy(&cur->x[SRC_TAP + 1], &prev->x[SRC_TAP], sizeof(double) * (NTAP - 1));
	memset(cur->z, 0, sizeof(cur->z));
	for (unsigned int src = 0; src < NSRC; ++src)
		for (unsigned int dst = 0; dst < NDST; ++dst)
			cur->z[dst] += m->w[src][dst] * cur->x[src];
	for (unsigned int u = 0; u < NU; ++u)
		c->u[u]->ops->forward(c->u[u], t,
			&cur->z[c->in_off[u]], &cur->y[c->out_off[u]]);
	return cur->z[DST_OUT];
}

static void forward_chunk(struct model *m, struct ctx *c,
	struct data *d, unsigned int offset)
{
	for (unsigned int i = 0; i < CHUNK_LEN; ++i)
		c->out[i] = model_step(m,  c, &c->st[i], &c->st[i + 1],
			d->dry[offset + i], offset + i);
}

static void chunk_backward(struct model *m, struct ctx *c,
	unsigned int offset, unsigned int steps, double *g)
{
	double dy[NUO] = {0};
	double dz[NDST];

	memset(g, 0, NP * sizeof(*g));

	for (int i = 0; i < NU; ++i)
		if (c->u[i]->ops->backward_begin)
			c->u[i]->ops->backward_begin(c->u[i]);

	for (unsigned int t = steps; t >= 1; --t) {
		struct model_state *st = &c->st[t];

		memset(dz, 0, sizeof(dz));
		dz[DST_OUT] += c->dout[t - 1];

		for (int i = 0; i < NU; ++i) {
			struct unit *u = c->u[i];
			if (u->ops->backward)
				u->ops->backward(u, offset + t - 1,
					&st->z[c->in_off[i]], &st->y[c->out_off[i]],
					&dy[c->out_off[i]], &dz[c->in_off[i]]);
		}

		for (int s = 0; s < NSRC; ++s) {
			double acc = 0;
			for (int d = 0; d < NDST; ++d) {
				g[s * NDST + d] += st->x[s] * dz[d];
				acc += m->w[s][d] * dz[d];
			}
			if (s < NUO)
				dy[s] = acc;
		}
	}
}

double chunk_bptt(struct model *m, struct ctx *c,
	struct data *d, unsigned int offset, double *g)
{
	double loss;
	forward_chunk(m, c, d, offset);
	loss = loss_nmse(c, d, offset, CHUNK_LEN);
	chunk_backward(m, c, offset, CHUNK_LEN, g);
	c->st[0] = c->st[CHUNK_LEN];
	return loss;
}

void forward(struct model *m, struct ctx *c, struct data *d,
	unsigned int offset, unsigned int steps, double *out)
{
	for (unsigned int i = 0; i < steps; ++i) {
		double y = model_step(m, c, &c->st[0], &c->st[1],
			d->dry[offset + i], offset + i);
		c->st[0] = c->st[1];
		if (out)
			out[i] = y;
	}
}
