// inc/bptt.h

#ifndef BPTT_H
#define BPTT_H

#include "common.h"
#include "model.h"
#include "data.h"

struct ctx;

struct ctx *ctx_create(void);
void ctx_reset(struct ctx *c);
void ctx_destroy(struct ctx *c);
double chunk_bptt(struct model *m, struct ctx *c,
	struct data *d, unsigned int offset, double *g);
void forward(struct model *m, struct ctx *c, struct data *d,
	unsigned int offset, unsigned int steps, double *out);

#endif
