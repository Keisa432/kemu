#ifndef KEMU_COMMON_H
#define KEMU_COMMON_H

#include <stdlib.h>
#include <stddef.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

#define container_of(_p, _t, _m) (_t*)((void*)_p - offsetof(_t, _m))

#define TODO(_s)                                  \
  do {                                            \
    fprintf(stderr, "TODO: %s:%s", __FILE__, _s); \
    abort();                                      \
  } while (0)

#ifdef __cplusplus
}
#endif

#endif  // KEMU_COMMON_H