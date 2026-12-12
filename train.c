// train.c

#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>
#include <time.h>
#include <pthread.h>

#include "common.h"
#include "train.h"
#include "data.h"
#include "model.h"
#include "rand.h"
#include "log.h"

struct adam {
	double lr, b1, b2, eps;
	unsigned long t;
	double m[NP], v[NP];
};

struct trainer {
	struct ctx c[NSEG];
	struct adam opt;
	double best_w[NP];
	double gmax;
	double g[NP];
};

struct job {
	struct trainer *tr;
	struct model *m;
	struct data *d;
	unsigned int next;
};

static void model_forward_step(struct model *m, struct ctx *c,
	struct data *d)
{
	struct model_state *st_prev = &c->st[c->steps];
	struct model_state *st_cur = &c->st[c->steps + 1];
	memcpy(st_cur->x, st_prev->y, sizeof(st_prev->y));
	st_cur->x[SRC_TAP] = d->dry[c->location];
	memcpy(&st_cur->x[SRC_TAP + 1], &st_prev->x[SRC_TAP],
		   sizeof(double) * (NTAP - 1));

	memset(&st_cur->z, 0, sizeof(st_cur->z));
	for (int s = 0; s < NSRC; ++s)
		for (int d = 0; d < NDST; ++d)
			st_cur->z[d] += m->w[s][d] * st_cur->x[s];

	for (int u = 0; u < NU; ++u)
		c->u[u]->ops->forward(c->u[u], c->location, &st_cur->z[c->in_off[u]],
							  &st_cur->y[c->out_off[u]]);

	c->out[c->steps] = st_cur->z[DST_OUT];
	++c->steps;
	++c->location;
}

static void model_forward(struct model *m, struct ctx *c,
	struct data *d, unsigned int steps)
{
	c->steps = 0;
	for (unsigned int step = 0; step < steps; ++step)
		model_forward_step(m, c, d);
}

static void model_backward(struct model *m, struct ctx *c,
	double *dout, unsigned int off, unsigned int T)
{
	double dy[NUO] = {0};
	double dz[NDST];
	double g[NSRC][NDST];

	memset(g, 0, sizeof(g));

	for (int i = 0; i < NU; ++i)
		if (c->u[i]->ops->backward_begin)
			c->u[i]->ops->backward_begin(c->u[i]);

	for (unsigned int t = T; t >= 1; --t) {
		struct model_state *st = &c->st[t];

		memset(dz, 0, sizeof(dz));
		dz[DST_OUT] += dout[t - 1];

		for (int i = 0; i < NU; ++i) {
			struct unit *u = c->u[i];
			if (u->ops->backward)
				u->ops->backward(u, off + t - 1,
					&st->z[c->in_off[i]], &st->y[c->out_off[i]],
					&dy[c->out_off[i]], &dz[c->in_off[i]]);
		}

		for (int s = 0; s < NSRC; ++s) {
			double acc = 0;
			for (int d = 0; d < NDST; ++d) {
				g[s][d] += st->x[s] * dz[d];
				acc += m->w[s][d] * dz[d];
			}
			if (s < NUO)
				dy[s] = acc;
		}
	}
	memcpy(c->gseg, g, sizeof(g));
}

static double loss_nmse(double *out, double *tg,
	double *dout, unsigned int T, double energy)
{
	double L = 0;
	double k = 1.0 / (T * energy);
	for (unsigned int t = 0; t < T; ++t) {
		double e = out[t] - tg[t];
		L += e * e;
		dout[t] = 2 * e * k;
	}
	return L * k;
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

static void adam_step(struct adam *a, double *p, double *g, unsigned int n)
{
	a->t++;
	double c1 = 1 - pow(a->b1, a->t), c2 = 1 - pow(a->b2, a->t);
	for (unsigned int i = 0; i < n; ++i) {
		a->m[i] = a->b1 * a->m[i] + (1 - a->b1) * g[i];
		a->v[i] = a->b2 * a->v[i] + (1 - a->b2) * g[i] * g[i];
		p[i] -= a->lr * (a->m[i] / c1) / (sqrt(a->v[i] / c2) + a->eps);
	}
}

static void adam_reset_moment(struct adam *a)
{
	memset(a->m, 0, sizeof(a->m));
	memset(a->v, 0, sizeof(a->v));
	a->t = 0;
}

static double eval_esr(struct model *m, struct ctx *c, struct data *d)
{
	double num = 0, den = 0;

	ctx_reset(c);
	for (unsigned int off = 0; off < d->n; off += CHUNK_LEN) {
		c->location = off;
		unsigned int steps =
			(d->n - off < CHUNK_LEN) ? d->n - off : CHUNK_LEN;
		
		model_forward(m, c, d, steps);
		for (unsigned int step = 0; step < steps; ++step) {
			if (off + step < WARM_LEN)
				continue;
			double y = d->wet[off + step];
			double e = c->out[step] - y;
			num += e * e;
			den += y * y;
		}
		c->st[0] = c->st[steps];
	}
	return num / den;
}

static void warmup(struct model *m, struct ctx *c, struct data *d)
{
	ctx_reset(c);
	for (unsigned int i = 0; i < WARM_LEN; i += CHUNK_LEN) {
		unsigned int steps = (WARM_LEN - i < CHUNK_LEN) ? WARM_LEN - i : CHUNK_LEN;
		model_forward(m, c, d, steps);
		c->st[0] = c->st[steps];
	}
}

static void seg_step(struct model *m, struct ctx *c, struct data *d)
{
	unsigned int loc = c->location;
	model_forward(m, c, d, CHUNK_LEN);
	c->loss = loss_nmse(c->out, &d->wet[loc], c->dout,
		CHUNK_LEN, d->energy);
	model_backward(m, c, c->dout, loc, CHUNK_LEN);
	c->st[0] = c->st[CHUNK_LEN];
}

static unsigned int job_take(struct job *j)
{
	return __atomic_fetch_add(&j->next, 1, __ATOMIC_RELAXED);
}

static void *chunk_worker(void *arg)
{
	struct job *j = arg;
	unsigned int seg;

	while ((seg = job_take(j)) < NSEG)
		seg_step(j->m, &j->tr->c[seg], j->d);
	return NULL;
}

static void *warmup_worker(void *arg)
{
	struct job *j = arg;
	unsigned int seg;

	while ((seg = job_take(j)) < NSEG) {
		warmup(j->m, &j->tr->c[seg], j->d);
	}
	return NULL;
}

static void run_threads(void *(*fn)(void *), struct job *j)
{
	pthread_t th[NTHREAD];
	int n = 0;

	j->next = 0;
	for (; n < NTHREAD - 1; ++n)
		if (pthread_create(&th[n], NULL, fn, j))
			break;
	fn(j);
	for (int i = 0; i < n; ++i)
		pthread_join(th[i], NULL);
}

double train(struct model *m, struct data *data_train, struct data *data_test)
{
	struct trainer *tr = calloc(1, sizeof(*tr));
	double best = NAN;
	unsigned int seg_len = data_train->n / NSEG;
	unsigned int nchunk = (seg_len - WARM_LEN - CHUNK_LEN) / CHUNK_LEN;
	unsigned int stall = 0, recover = 0;

	if (!tr) return NAN;
	struct job job = {
		.tr = tr,
		.m = m,
		.d = data_train,
	};
	tr->opt = (struct adam){
		.lr = LR_INIT,
		.b1 = 0.9,
		.b2 = 0.999,
		.eps = 1e-8,
	};
	for (unsigned int i = 0; i < NSEG; ++i) {
		if (ctx_init(&tr->c[i])) {
			while (i--) ctx_free(&tr->c[i]);
			free(tr);
			return NAN;
		}
	}

	best = eval_esr(m, &tr->c[0], data_test);
	memcpy(tr->best_w, m->w, sizeof(m->w));

	for (unsigned int ep = 1; ep <= EPOCHS; ++ep) {
		double lsum = 0, esr = NAN;
		int diverged = 0;
		unsigned int phase = (unsigned int)(urand() * CHUNK_LEN);

		tr->gmax = 0;
		for (unsigned int seg = 0; seg < NSEG; ++seg)
			tr->c[seg].location = seg * seg_len + phase;
		run_threads(warmup_worker, &job);

		for (unsigned int cnk = 0; cnk < nchunk; ++cnk) {

			run_threads(chunk_worker, &job);

			double l = 0;
			memset(tr->g, 0, sizeof(tr->g));
			for (unsigned int seg = 0; seg < NSEG; ++seg) {
				if (!isfinite(tr->c[seg].loss)) {
					diverged = 1;
					break;
				}
				l += tr->c[seg].loss;
				for (unsigned int i = 0; i < NP; ++i)
					tr->g[i] += tr->c[seg].gseg[i];
			}
			if (diverged)
				break;
			for (unsigned int i = 0; i < NP; ++i)
				tr->g[i] /= NSEG;

			double gn = grad_clip(tr->g, NP, CLIP_NORM);
			if (!isfinite(gn)) {
				diverged = 1;
				break;
			}
			if (gn > tr->gmax)
				tr->gmax = gn;
			adam_step(&tr->opt, &m->w[0][0], tr->g, NP);
			lsum += l / nchunk;
		}
		if (!diverged)
			esr = eval_esr(m, &tr->c[0], data_test);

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

		int significant = esr < best * (1.0 - MIN_REL_IMPROVE);
		if (esr < best) {
			best = esr;
			memcpy(tr->best_w, m->w, sizeof(m->w));
		}
		if (significant)
			stall = 0;
		else if (++stall >= PATIENCE) {
			tr->opt.lr *= LR_DECAY;
			stall = 0;
		}

		pinfo("ep %u train %.5f valid %.5f lr %.1e |g|max %6.2f\n",
			ep, lsum / NSEG, esr, tr->opt.lr, tr->gmax);
		fflush(stdout);

		if (tr->opt.lr < LR_MIN)
			break;
	}

	memcpy(m->w, tr->best_w, sizeof(m->w));
	for (unsigned int i = 0; i < NSEG; ++i) {
		ctx_free(&tr->c[i]);
	}
	free(tr);

	return best;
}
