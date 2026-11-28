#ifndef _COMPAT_SYS_TYPES_H
#define _COMPAT_SYS_TYPES_H

#include <stddef.h>
#include <stdint.h>

typedef long ssize_t;
typedef long off_t;
typedef int mode_t;
typedef unsigned int dev_t;
typedef unsigned int ino_t;
typedef unsigned int nlink_t;
typedef unsigned int uid_t;
typedef unsigned int gid_t;

#ifndef _TIME_T_DECLARED
typedef long time_t;
#define _TIME_T_DECLARED
#endif

#endif
