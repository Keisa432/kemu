#ifndef KEMU_PLATFORM_H
#define KEMU_PLATFORM_H

#include "kemu_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef int kemu_interval_t;
typedef struct kemu_term_s kemu_term_t;

/* Time ***********************************************************************/

kemu_interval_t kemu_time_get_us();

/* Terminal *******************************************************************/

kemu_term_t* kemu_term_init(void);
void kemu_term_shutdown(kemu_term_t* t);

#ifdef __cplusplus
}
#endif

#endif  // KEMU_PLATFORM_H