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
