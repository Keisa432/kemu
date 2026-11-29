#ifndef KEMU_PLATFORM_H
#define KEMU_PLATFORM_H

#include "kemu_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int kemu_interval_t;

kemu_interval_t kemu_time_get_us();


#ifdef __cplusplus
}
#endif

#endif // KEMU_PLATFORM_H