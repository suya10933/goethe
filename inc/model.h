// inc/model.h

#ifndef MODEL_H
#define MODEL_H

#include "common.h"
#include "units.h"

struct model {
	double w[NSRC][NDST];
};

void model_init_weights(struct model *m);

#endif
