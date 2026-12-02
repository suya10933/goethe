// inc/train.h

#ifndef TRAIN_H
#define TRAIN_H

struct model;
struct data;
double train(struct model *m, struct data *data_train, struct data *data_test);

#endif
