// inc/data.h

#ifndef DATA_H
#define DATA_H

struct data {
	double *dry;
	double *wet;
	unsigned int n;
	double energy;
};

int data_open(struct data *d, char *dry_path, char *wet_path);
void data_close(struct data *d);

#endif
