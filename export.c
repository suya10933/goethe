// export.c

#include <stdio.h>
#include <errno.h>
#include <math.h>

#include "common.h"
#include "export.h"
#include "model.h"

int model_export_faust(struct model *m, char *path)
{
	FILE *f = fopen(path, "w");
	if (!f)
		return -errno;
	static unsigned int del_k[] = { DELAY_K };

	fprintf(f, "// Written by Goethe.\n\n");
	fprintf(f, "import(\"stdfaust.lib\");\n");
	fprintf(f, "// sr %d, latency %d samples\n", SAMPLE_RATE, LATENCY);
	fprintf(f, "lim(v) = %.17e * ma.tanh(v / %.17e);\n\n", U_LIM, U_LIM);

	fprintf(f, "step(");
	for (int i = 0; i < NUO; ++i)
		fprintf(f, "y%d, ", i);
	fprintf(f, "x) = ");
	for (int i = 0; i < NUO; ++i)
		fprintf(f, "o%d, ", i);
	fprintf(f, "z%d\nwith {\n", DST_OUT);

	for (int i = 0; i < NTAP; ++i)
		fprintf(f, "\tt%d = x@%d;\n", i, i);

	for (int d = 0; d < NDST; ++d) {
		fprintf(f, "\tz%d = 0", d);
		for (int s = 0; s < NSRC; ++s) {
			double w = m->w[s][d];
			if (w == 0.0)
				continue;
			fprintf(f, " %c %.17e*%c%d", w < 0 ? '-' : '+', fabs(w),
				s < NUO ? 'y' : 't', s < NUO ? s : s - SRC_TAP);
		}
		fprintf(f, ";\n");
	}

	int o = 0, i = 0;
	for (int k = 0; k < NU_DELAY; ++k, ++o, ++i)
		fprintf(f, "\to%d = lim(z%d) @ %u;\n", o, i,
			(1u << del_k[k]) - 1);
	for (int k = 0; k < NU_TANH; ++k, ++o, ++i)
		fprintf(f, "\to%d = ma.tanh(z%d);\n", o, i);
	for (int k = 0; k < NU_MUL; ++k, ++o, i += 2)
		fprintf(f, "\to%d = lim(z%d) * lim(z%d);\n", o, i, i + 1);
	for (int k = 0; k < NU_CONST; ++k, ++o)
		fprintf(f, "\to%d = 1;\n", o);

	fprintf(f, "};\n\nprocess = step ~ si.bus(%d) : (si.block(%d), _);\n",
		NUO, NUO);
	return fclose(f) ? -errno : 0;
}
