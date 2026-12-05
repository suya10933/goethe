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

static struct model m;

int main(int argc, char *argv[])
{
	if (argc != 6)
		goto usage;

	struct data data_train;
	struct data data_test;
	unsigned long long seed = (unsigned long long)time(NULL);
	init_rand(seed);

	if (data_open(&data_train, argv[1], argv[2]))
		return 1;
	if (data_open(&data_test, argv[3], argv[4]))
		return 1;
	model_init_weights(&m);

	double best = train(&m, &data_train, &data_test);
	printf("best: %f\n", best);

	model_export_faust(&m, argv[5]);

	data_close(&data_train);
	data_close(&data_test);
	return 0;

usage:
	printf("usage: %s "
		"<TRAIN_DRY_WAV_PATH> <TRAIN_WET_WAV_PATH> "
		"<TEST_DRY_WAV_PATH> <TEST_WET_WAV_PATH> "
		"<FAUST_PATH>\n", argv[0]);
	return 1;
}
