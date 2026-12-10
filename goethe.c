// goethe.c

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#include "common.h"
#include "data.h"
#include "units.h"
#include "model.h"
#include "rand.h"
#include "train.h"
#include "export.h"
#include "log.h"

static struct model m;

int main(int argc, char *argv[])
{
	if (argc != 4)
		goto usage;

	struct dataset ds;
	unsigned long long seed = (unsigned long long)time(NULL);
	init_rand(seed);
	init_log();

	if (dataset_open(&ds, argv[1], argv[2]))
		return 1;
	model_init_weights(&m);

	double best = train(&m, &ds.train, &ds.valid);
	pinfo("best: %f\n", best);

	model_export_faust(&m, argv[3]);

	dataset_close(&ds);
	return 0;

usage:
	printf("usage: %s "
		"<DRY_WAV_PATH> <WET_WAV_PATH> "
		"<FAUST_PATH>\n", argv[0]);
	return 1;
}
