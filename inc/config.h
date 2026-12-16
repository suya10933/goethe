// inc/config.h

#ifndef CONFIG_H
#define CONFIG_H

#define DELAY_K				0,0,\
							1,1,\
							2,2,\
							3,3,\
							4,4,\
							5,5,\
							6,6,\
							7,7,\
							8,8,\
							9,9

#define NU_DELAY			20
#define NU_TANH				50
#define NU_MUL				20
#define NU_CONST			1

#define U_LIM				4.0

#define EPOCHS				160

#define SAMPLE_RATE			48000
#define VALID_R				0.10
#define NSEG				16
#define WARM_LEN			48000
#define CHUNK_LEN			4096
#define BPTT_LEN			(SAMPLE_RATE*5)

#define LATENCY				6

#define LR_INIT				(1e-4*6)
#define LR_DECAY			0.5
#define LR_MIN				(1e-5)
#define PATIENCE			10
#define MIN_REL_IMPROVE		1e-3
#define CLIP_NORM			1.0
#define MAX_RECOVER			5

#define NTHREAD				16

#endif
