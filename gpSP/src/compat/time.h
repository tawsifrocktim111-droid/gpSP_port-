#ifndef __TIME
#define __TIME

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef _TIME_T_DECLARED
typedef long time_t;
#define _TIME_T_DECLARED
#endif

time_t time(time_t*);

#ifdef __cplusplus
}
#endif

#endif
