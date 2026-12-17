// inc/config.h

#ifndef CONFIG_H
#define CONFIG_H

/* unit config begin */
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
#define NU_TANH				40
#define NU_MUL				20
#define NU_CONST			1

#define U_LIM				4.0
/* unit config end*/

/* audio file and bptt config begin */
#define SAMPLE_RATE			48000
#define VALID_R				0.10
#define NSEG				16
#define CHUNK_LEN			4096
#define BPTT_LEN			9600
#define LATENCY				6
/* audio file and bptt config end */

#define NTHREAD				16

#define CLIP_NORM			1.0

#define PRESET_SMOKE		0
#define PRESET_QUICK		1
#define PRESET_NORMAL		2
#define PRESET_THOROUGH		3

#define TRAIN_PRESET		PRESET_NORMAL

#if TRAIN_PRESET == PRESET_SMOKE
	#define EPOCHS				2
	#define LR_INIT				(6e-4)
	#define LR_DECAY			0.5
	#define LR_MIN				(1e-4)
	#define PATIENCE			1
	#define MIN_REL_IMPROVE		(1e-3)
	#define MAX_RECOVER			0
#elif TRAIN_PRESET == PRESET_QUICK
	#define EPOCHS				12
	#define LR_INIT				(1e-3)
	#define LR_DECAY			0.5
	#define LR_MIN				(5e-5)
	#define PATIENCE			2
	#define MIN_REL_IMPROVE		(2e-3)
	#define MAX_RECOVER			2
#elif TRAIN_PRESET == PRESET_NORMAL
	#define EPOCHS				40
	#define LR_INIT				(6e-4)
	#define LR_DECAY			0.5
	#define LR_MIN				(1e-5)
	#define PATIENCE			5
	#define MIN_REL_IMPROVE		(1e-3)
	#define MAX_RECOVER			3
#elif TRAIN_PRESET == PRESET_THOROUGH
	#define EPOCHS				120
	#define LR_INIT				(6e-4)
	#define LR_DECAY			0.5
	#define LR_MIN				(3e-6)
	#define PATIENCE			10
	#define MIN_REL_IMPROVE		(5e-4)
	#define MAX_RECOVER			5
#else
	#error "unknown TRAIN_PRESET"
#endif

#endif
