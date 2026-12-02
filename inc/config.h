// inc/config.h

#ifndef CONFIG_H
#define CONFIG_H

#define DELAY_K				0,0,0,0,0,\
							1,1,1,1,1,\
							2,2,2,2,2,\
							3,3,3,3,3,\
							4,4,4,4,4,\
							5,5,5,5,5,\
							6,6,6,6,6,\
							7,7,7,7,7,\
							8,8,8,8,8,\
							9,9,9,9,9\

#define NU_DELAY			50
#define NU_TANH				30
#define NU_MUL				15
#define NU_CONST			1

#define U_LIM				4.0

#define EPOCHS				160

#define SAMPLE_RATE			48000
#define SEG_LEN				(48000*2)
#define WARM_LEN			48000
#define CHUNK_LEN			(SEG_LEN - WARM_LEN)
#define VALID_RATIO			0.15

#define LATENCY				3

#define LR_INIT				(1e-4*6)
#define LR_DECAY			0.5
#define LR_MIN				(1e-5*6)
#define PATIENCE			3
#define MIN_REL_IMPROVE		1e-3
#define CLIP_NORM			1.0
#define MAX_RECOVER			5

#endif
