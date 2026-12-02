// inc/data.h

#ifndef DATA_H
#define DATA_H

struct data {
	double *dry;
	double *wet;
	unsigned int n;
	unsigned int n_train;
	double energy;
};

struct pair {
	double *dry;
	double *wet;
	unsigned int len;
	unsigned int off;
};

int data_open(struct data *d, char *dry_path, char *wet_path);
void data_close(struct data *d);
void data_get_pair(struct data *d, struct pair *p);

#endif
