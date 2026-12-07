// inc/data.h

#ifndef DATA_H
#define DATA_H

struct data {
	double *dry;
	double *wet;
	unsigned int n;
	double energy;
};

struct dataset {
	struct data all;
	struct data train;
	struct data valid;
};

static inline unsigned int valid_len(unsigned int min_n)
{
	return (unsigned int)(min_n * VALID_R);
}

double *load_wav(char *path, unsigned int *frame);
int dataset_open(struct dataset *ds, char *dry_path, char *wet_path);
void dataset_close(struct dataset *ds);

#endif
