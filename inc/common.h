// inc/common.h

#ifndef COMMON_H
#define COMMON_H

#include "config.h"

#define NU					(NU_DELAY+NU_TANH+\
							NU_MUL+NU_CONST)

#define U_DELAY_NI			1
#define U_DELAY_NO			1
#define U_TANH_NI			1
#define U_TANH_NO			1
#define U_MUL_NI			2
#define U_MUL_NO			1
#define U_CONST_NI			0
#define U_CONST_NO			1

/* Number of all units' outputs */
#define NUO					((NU_DELAY*U_DELAY_NO)+\
							(NU_TANH*U_TANH_NO)+\
							(NU_MUL*U_MUL_NO)+\
							(NU_CONST*U_CONST_NO))

/* Number of all units' inputs */
#define NUI					((NU_DELAY*U_DELAY_NI)+\
							(NU_TANH*U_TANH_NI)+\
							(NU_MUL*U_MUL_NI)+\
							(NU_CONST*U_CONST_NI))

#define NTAP				(LATENCY+1)
#define NSRC				(NUO+NTAP)
#define NDST				(NUI+1)
#define SRC_TAP				NUO
#define DST_OUT				NUI
#define NP					(NSRC*NDST)

#endif
