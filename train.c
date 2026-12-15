// train.c

#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include "common.h"
#include "train.h"
#include "bptt.h"
#include "adam.h"
#include "data.h"
#include "model.h"
#include "rand.h"
#include "log.h"

struct trainer {
	struct model *m;
	struct data *d;
	struct ctx *c[NSEG];
	struct adam opt;
	double loss[NSEG];
	double gseg[NSEG][NP];
	double g[NP];
	double gmax;
	double best_w[NP];
	unsigned int offset[NSEG];
};

typedef void (*seg_fn)(struct trainer *tr, unsigned int s);

struct run {
	struct trainer *tr;
	seg_fn fn;
	unsigned int next;
};

static void trainer_destroy(struct trainer *tr)
{
	for (unsigned int seg = 0; seg < NSEG; ++seg)
		if (tr->c[seg])
			ctx_destroy(tr->c[seg]);
	free(tr);
}

static struct trainer *trainer_create(struct model *m,
	struct data *d)
{
	struct trainer *tr = calloc(1, sizeof(*tr));
	if (!tr)
		return NULL;

	tr->m = m;
	tr->d = d;
	for (unsigned int seg = 0; seg < NSEG; ++seg) {
		tr->c[seg] = ctx_create();
		if (!tr->c[seg]) {
			trainer_destroy(tr);
			return NULL;
		}
	}
	adam_init(&tr->opt);
	return tr;
}

static void *run_worker(void *arg)
{
	struct run *r = arg;
	unsigned int s;

	while ((s = __atomic_fetch_add(&r->next, 1, __ATOMIC_RELAXED))
		< NSEG)
		r->fn(r->tr, s);

	return NULL;
}

static void run_segs(struct trainer *tr, seg_fn fn)
{
	struct run r = {
		.tr = tr,
		.fn = fn,
		.next = 0,
	};
	pthread_t th[NTHREAD - 1];
	unsigned int n = 0;

	for (; n < NTHREAD - 1; ++n)
		if (pthread_create(&th[n], NULL, run_worker, &r))
			break;
	run_worker(&r);
	for (unsigned int i = 0; i < n; ++i)
		pthread_join(th[i], NULL);
}

static void seg_warmup(struct trainer *tr, unsigned int s)
{
	ctx_reset(tr->c[s]);
	forward(tr->m, tr->c[s], tr->d, tr->offset[s], WARM_LEN, NULL);
	tr->offset[s] += WARM_LEN;
}

static void seg_bptt(struct trainer *tr, unsigned int s)
{
	tr->loss[s] =
		chunk_bptt(tr->m, tr->c[s], tr->d, tr->offset[s], tr->gseg[s]);
	tr->offset[s] += CHUNK_LEN;
}

static double grad_clip(double *g, unsigned int n, double maxn)
{
	double s = 0;

	for (unsigned int i = 0; i < n; ++i)
		s += g[i] * g[i];
	double nrm = sqrt(s);
	if (nrm > maxn)
		for (unsigned int i = 0; i < n; ++i)
			g[i] *= maxn / nrm;
	return nrm;
}

static double eval_esr(struct trainer *tr, struct data *d)
{
	struct ctx *c = tr->c[0];
	double *out = calloc(d->n, sizeof(double));
	double num = 0, den = 0;

	ctx_reset(c);
	forward(tr->m, c, d, 0, d->n, out);
	for (unsigned int t = WARM_LEN; t < d->n; ++t) {
		double e = out[t] - d->wet[t];
		num += e * e;
		den += d->wet[t] * d->wet[t];
	}

	free(out);
	return num / den;
}

static double reduce(struct trainer *tr)
{
	double l = 0;

	memset(tr->g, 0, sizeof(tr->g));
	for (unsigned int seg = 0; seg < NSEG; ++seg) {
		l += tr->loss[seg];
		for (unsigned int i = 0; i < NP; ++i)
			tr->g[i] += tr->gseg[seg][i];
	}
	for (unsigned int i = 0; i < NP; ++i)
		tr->g[i] /= NSEG;
	return l / NSEG;
}

static double train_epoch(struct trainer *tr)
{
	unsigned int seg_len = tr->d->n / NSEG;
	unsigned int nchunk = (seg_len - WARM_LEN - CHUNK_LEN) / CHUNK_LEN;
	unsigned int phase = (unsigned int)(urand() * CHUNK_LEN);
	double lsum = 0;

	tr->gmax = 0;
	for (unsigned int seg = 0; seg < NSEG; ++seg)
		tr->offset[seg] = seg * seg_len + phase;
	run_segs(tr, seg_warmup);

	for (unsigned int k = 0; k < nchunk; ++k) {
		run_segs(tr, seg_bptt);

		double l = reduce(tr);
		double gn = grad_clip(tr->g, NP, CLIP_NORM);
		if (!isfinite(l) || !isfinite(gn))
			return NAN;
		if (gn > tr->gmax)
			tr->gmax = gn;
		adam_step(&tr->opt, &tr->m->w[0][0], tr->g);
		lsum += l;
	}
	return lsum / nchunk;
}

double train(struct model *m, struct data *data_train, struct data *data_test)
{
	struct trainer *tr = trainer_create(m, data_train);
	unsigned int stall = 0, recover = 0;

	if (!tr)
		return NAN;

	double best = eval_esr(tr, data_test);
	memcpy(tr->best_w, m->w, sizeof(m->w));

	for (unsigned int ep = 1; ep <= EPOCHS; ++ep) {
		double loss = train_epoch(tr);
		double esr = isfinite(loss) ? eval_esr(tr, data_test) : NAN;

		if (!isfinite(esr)) {
			if (++recover > MAX_RECOVER) {
				perro("train: diverged. giving up...\n");
				break;
			}
			memcpy(m->w, tr->best_w, sizeof(m->w));
			adam_reset_moment(&tr->opt);
			tr->opt.lr *= LR_DECAY;
			stall = 0;
			continue;
		}

		if (esr < best * (1.0 - MIN_REL_IMPROVE))
			stall = 0;
		else if (++stall >= PATIENCE) {
			tr->opt.lr *= LR_DECAY;
			stall = 0;
		}
		if (esr < best) {
			best = esr;
			memcpy(tr->best_w, m->w, sizeof(m->w));
		}

		pinfo("ep %u train %.5f valid %.5f lr %.1e |g|max %6.2f\n",
			ep, loss, esr, tr->opt.lr, tr->gmax);
		fflush(stdout);

		if (tr->opt.lr < LR_MIN)
			break;
	}
	memcpy(m->w, tr->best_w, sizeof(m->w));
	trainer_destroy(tr);
	return best;
}
