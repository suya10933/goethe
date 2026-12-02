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

static double *load_wav(char *path, unsigned int *frame)
{
	unsigned int ch, rate;
	drwav_uint64 n;
	float *f =
		drwav_open_file_and_read_pcm_frames_f32(path, &ch, &rate, &n, NULL);
	if (!f) {
		fprintf(stderr, "%s: cannot read wav\n", path);
		return NULL;
	}
	if (rate != SAMPLE_RATE || ch != 1) {
		fprintf(stderr, "%s: %u Hz %u ch (need %d Hz 1 ch)\n",
				path, rate, ch, SAMPLE_RATE);
		drwav_free(f, NULL);
		return NULL;
	}
	double *d = malloc((unsigned int)n * sizeof(*d));
	if (d)
		for (unsigned int i = 0; i < (unsigned int)n; ++i)
			d[i] = f[i];

	drwav_free(f, NULL);
	*frame = (unsigned int)n;
	return d;
}

int data_open(struct data *d, char *dry_path, char *wet_path)
{
	unsigned int nd = 0;
	unsigned int nw = 0;

	memset(d, 0, sizeof(*d));
	d->dry = load_wav(dry_path, &nd);
	d->wet = load_wav(wet_path, &nw);
	if (!d->dry || !d->wet)
		goto fail;

	if (nd != nw)
		fprintf(stderr,
				"wav length differs (dry %u, wet %u), using shorter\n",
				nd, nw);
	d->n = nd < nw ? nd : nw;
	d->n_train = (unsigned int)(d->n * (1.0 - VALID_RATIO));
	if (d->n_train < SEG_LEN || d->n - d->n_train < SEG_LEN) {
		fprintf(stderr, "too short: %u frames\n", d->n);
		goto fail;
	}

	memmove(&d->wet[LATENCY], d->wet,
			(d->n - LATENCY) * sizeof(*d->wet));
	memset(d->wet, 0, LATENCY * sizeof(*d->wet));

	for (unsigned int i = 0; i < d->n_train; ++i)
		d->energy += d->wet[i] * d->wet[i];
	d->energy /= (double)(d->n_train);
	if (d->energy < 1e-12) {
		fprintf(stderr, "%s: wet is silent\n", wet_path);
		goto fail;
	}
	return 0;

fail:
	data_close(d);
	return -EINVAL;
}

void data_close(struct data *d)
{
	free(d->dry);
	free(d->wet);
	memset(d, 0, sizeof(*d));
}

void data_get_pair(struct data *d, struct pair *p)
{
	unsigned int off = (unsigned int)(urand() * (double)(d->n_train - SEG_LEN + 1));

	p->dry = &d->dry[off];
	p->wet = &d->wet[off];
	p->len = SEG_LEN;
	p->off = off;
}
