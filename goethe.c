// goethe.c

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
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

#define PATH_MAX	32

static struct model m;

int main(int argc, char *argv[])
{
	int opt;
	char *dry_path = NULL;
	char *wet_path = NULL;
	char *export_path = NULL;
	unsigned long long seed = 0;


	while ((opt = getopt(argc, argv, "d:w:o:s:")) != -1) {
		switch (opt) {
		case 'd':
			dry_path = malloc(strlen(optarg));
			memcpy(dry_path, optarg, strlen(optarg));
			break;
		case 'w':
			wet_path = malloc(strlen(optarg));
			memcpy(wet_path, optarg, strlen(optarg));
			break;
		case 'o':
			export_path = malloc(strlen(optarg));
			memcpy(export_path, optarg, strlen(optarg));
			break;
		case 's':
			seed = atoll(optarg);
			break;
		default:
			goto usage;
		}
	}

	if (dry_path == NULL || wet_path == NULL ||
		export_path == NULL)
		goto usage;

	struct dataset ds;
	if (!seed) seed = time(NULL);
	init_rand(seed);
	init_log();

	if (dataset_open(&ds, dry_path, wet_path))
		return 1;
	model_init_weights(&m);

	double best = train(&m, &ds.train, &ds.valid);
	pinfo("best: %f\n", best);

	model_export_faust(&m, export_path);

	pinfo("exported faust to %s\n", export_path);

	dataset_close(&ds);
	free(dry_path);
	free(wet_path);
	free(export_path);

	return 0;

usage:
	printf("usage: %s "
		"-d <DRY_WAV_PATH> -w <WET_WAV_PATH> "
		"-o <FAUST_EXPORT_PATH> [-s <SEED>]\n", argv[0]);
	return 1;
}
