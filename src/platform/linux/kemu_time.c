#include "kemu_platform.h"
#include "time.h"

#define KEMU_TIME_SEC_TO_US 1000000
#define KEMU_TIME_NS_TO_US  1000

kemu_interval_t kemu_time_get_us(void) {
  struct timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) == -1) {
    fprintf(stderr, "Could not get time");
    abort();
  }

  return (ts.tv_sec * KEMU_TIME_SEC_TO_US) + (ts.tv_nsec / KEMU_TIME_NS_TO_US);
}
