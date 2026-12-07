// data.c

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <errno.h>

#include "common.h"
#include "rand.h"
#include "data.h"

#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"

double *load_wav(char *path, unsigned int *frame)
{
	unsigned int ch, rate;
	drwav_uint64 n;
	float *f =
		drwav_open_file_and_read_pcm_frames_f32(path, &ch, &rate, &n, NULL);
	if (!f) {
		fprintf(stderr, "%s: cannot read wav\n", path);
		return NULL;
	}
	if (rate != SAMPLE_RATE) {
		fprintf(stderr, "%s: %u Hz (need %d Hz)\n", path, rate, SAMPLE_RATE);
		drwav_free(f, NULL);
		return NULL;
	}
	double *d = malloc((unsigned int)n * sizeof(*d));
	if (!d) {
		perror("malloc");
		return NULL;
	}
	if (ch != 1)
		printf("%s: %u ch detected. using first channel.\n", path, ch);
	for (unsigned int i = 0; i < (unsigned int)n; ++i)
		d[i] = f[i * ch];

	drwav_free(f, NULL);
	*frame = (unsigned int)n;
	return d;
}

static double mean_sq(const double *x, unsigned int n)
{
	double e = 0;
	for (unsigned int i = 0; i < n; ++i)
		e += x[i] * x[i];
	return e / n;
}

int dataset_open(struct dataset *ds, char *dry_path, char *wet_path)
{
	struct data *a = &ds->all;
	unsigned int nd = 0, nw = 0;
	unsigned int min_n, valid_n, train_n, split, end;

	memset(ds, 0, sizeof(*ds));
	a->dry = load_wav(dry_path, &nd);
	a->wet = load_wav(wet_path, &nw);
	if (!a->dry || !a->wet)
		goto fail;

	min_n = nd / NSEG;
	valid_n = valid_len(min_n);
	train_n = min_n - valid_n;
	split = NSEG * train_n;
	end = NSEG * min_n;

	if (nd % NSEG)
		fprintf(stderr, "%s: %u frames, not a multiple of NSEG (%d)\n",
				dry_path, nd, NSEG);
	if (nd != nw) {
		fprintf(stderr, "length differs: dry=%u, wet=%u\n",
				nd, nw);
		goto fail;
	}
	if (train_n < WARM_LEN + 2 * CHUNK_LEN || valid_n == 0) {
		fprintf(stderr, "too short: train %u, valid %u frames per seg\n",
				train_n, valid_n);
		goto fail;
	}

	a->n = end;
	memmove(&a->wet[LATENCY], a->wet, (end - LATENCY) * sizeof(*a->wet));
	memset(a->wet, 0, LATENCY * sizeof(*a->wet));

	ds->train = (struct data){
		.dry = a->dry,
		.wet = a->wet,
		.n = split,
		.energy = mean_sq(a->wet, split),
	};
	ds->valid = (struct data){
		.dry = a->dry + split - WARM_LEN,
		.wet = a->wet + split - WARM_LEN,
		.n = end - split + WARM_LEN,
		.energy = mean_sq(a->wet + split, end - split),
	};
	if (ds->train.energy < 1e-12 || ds->valid.energy <1e-12) {
		fprintf(stderr, "%s: wet is silent\n", wet_path);
		goto fail;
	}
	printf("seg %u = train %u + valid %u, split at %u / %u\n",
		min_n, train_n, valid_n, split, end);
	return 0;
fail:
	dataset_close(ds);
	return -EINVAL;
}

void dataset_close(struct dataset *ds)
{
	free(ds->all.dry);
	free(ds->all.wet);
	memset(ds, 0, sizeof(*ds));
}
