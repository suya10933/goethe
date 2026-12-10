// gen_dry.c

#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <limits.h>

#include "common.h"
#include "dr_wav.h"
#include "data.h"
#include "log.h"

#undef PATH_MAX
#define PATH_MAX			32

int main(int argc, char *argv[])
{
	int ret;
	double *wav[NSEG] = {0};
	double *dry = NULL;
	float *frames = NULL;
	char *path[NSEG];
	char buf[NSEG][PATH_MAX];
	unsigned int seg_n[NSEG];
	unsigned int min_n;
	unsigned int train_n;
	unsigned int valid_n;
	unsigned int dry_n;
	drwav_data_format format;
	format.container		= drwav_container_riff;
	format.format			= DR_WAVE_FORMAT_IEEE_FLOAT;
	format.channels			= 1;
	format.sampleRate		= SAMPLE_RATE;
	format.bitsPerSample	= 32;
	drwav dw;

	init_log();

	if (argc == NSEG + 1)
		for (unsigned int seg = 0; seg < NSEG; ++seg)
			path[seg] = argv[seg + 1];
	else if (argc == 1) {
		for (unsigned int seg = 0; seg < NSEG; ++seg) {
			snprintf(buf[seg], PATH_MAX, "./dry%u.wav", seg);
			path[seg] = buf[seg];
		}
	}
	else
		goto usage;
	
	for (unsigned int seg = 0; seg < NSEG; ++seg) {
		wav[seg] = load_wav(path[seg], &seg_n[seg]);
		if (!wav[seg]) {
			ret = 1;
			goto free_and_exit;
		}
	}

	min_n = UINT_MAX;
	for (unsigned int seg = 0; seg < NSEG; ++seg)
		if (min_n > seg_n[seg])
			min_n = seg_n[seg];
	valid_n = valid_len(min_n);
	train_n = min_n - valid_n;
	dry_n = min_n * NSEG;

	dry = malloc(dry_n * sizeof(*dry));
	if (!dry) {
		perro("dry: malloc failed.\n");
		ret = 1;
		goto free_and_exit;
	}

	for (unsigned int seg = 0; seg < NSEG; ++seg) {
		for (unsigned int n = 0; n < train_n; ++n)
			dry[seg * train_n + n] = wav[seg][n];
		for (unsigned int n = 0; n < valid_n; ++n)
			dry[train_n * NSEG + valid_n * seg + n] =
				wav[seg][train_n + n];
	}

	frames = malloc(dry_n * sizeof(*frames));
	if (!frames) {
		perro("frames: malloc failed.\n");
		ret = 1;
		goto free_and_exit;
	}

	if (!drwav_init_file_write(&dw, "dry.wav", &format, NULL)) {
		perro("dry.wav: cannot open for writing.\n");
		ret = 1;
		goto free_and_exit;
	}

	drwav_uint64 totalFrames = dry_n;
	for (unsigned int i = 0; i < dry_n; ++i)
		frames[i] = (float)dry[i];
	drwav_write_pcm_frames(&dw, totalFrames, frames);

	drwav_uninit(&dw);

	ret = 0;
free_and_exit:
	for (unsigned int seg = 0; seg < NSEG; ++seg)
		if (wav[seg])
			free(wav[seg]);
	if (dry)
		free(dry);
	if (frames)
		free(frames);
	return ret;
usage:
	printf("usage: %s "
		"<DRY_WAV0> <DRY_WAV1> ... <DRY_WAV[NSEG]>\n"
		"or no args with dry[0..NSEG].wav files in the "
		"same directory.\n", argv[0]);
	return 1;
}
