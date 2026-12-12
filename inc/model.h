// inc/model.h

#ifndef MODEL_H
#define MODEL_H

#include "common.h"
#include "units.h"

struct model {
	double w[NSRC][NDST];
};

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
	double gseg[NP];
	unsigned int steps;
	unsigned int location;
	double loss;
};

void model_init_weights(struct model *m);
int ctx_init(struct ctx *c);
void ctx_reset(struct ctx *c);
void ctx_free(struct ctx *c);

#endif
