// model.c

#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>

#include "common.h"
#include "model.h"
#include "units.h"
#include "rand.h"

void model_init_weights(struct model *m)
{
	double sig = 0.5 / sqrt(NSRC);

	for (int s = 0; s < NSRC; ++s)
		for (int d = 0; d < NDST; ++d)
			m->w[s][d] = (d == DST_OUT) ? 0.0 : sig * grand();
}

int ctx_init(struct ctx *c)
{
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
			ctx_free(c);
			return -ENOMEM;
		}
		c->in_off[i] = pin;
		pin += c->u[i]->ops->ni;
		c->out_off[i] = pout;
		pout += c->u[i]->ops->no;
	}
	assert(n == NU && pin == NUI && pout == NUO);

	ctx_reset(c);
	return 0;
}

void ctx_reset(struct ctx *c)
{
	for (int i = 0; i < NU; ++i)
		if (c->u[i]->ops->reset)
			c->u[i]->ops->reset(c->u[i]);
	memset(&c->st[0], 0, sizeof(c->st[0]));
}

void ctx_free(struct ctx *c)
{
	for (unsigned int i = 0; i < NU; ++i) {
		if (c->u[i] && c->u[i]->ops->destroy)
			c->u[i]->ops->destroy(c->u[i]);
		c->u[i] = NULL;
	}
}
