#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

extern "C" int __cxa_guard_acquire(volatile int *g) { return !*g; }
extern "C" void __cxa_guard_release(volatile int *g) { *g = 1; }
extern "C" void __cxa_guard_abort(volatile int *) {}


