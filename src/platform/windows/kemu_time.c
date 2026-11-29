#include <windows.h>

#include "kemu_platform.h"

kemu_interval_t kemu_time_get_us(void) {
  WINBOOL ret;
  LARGE_INTEGER counter, frequency;

  ret = QueryPerformanceFrequency(&frequency);
  if (ret == FALSE) {
    fprintf(stderr, "Could not retrieve frequency\n");
    abort();
  }
  ret = QueryPerformanceCounter(&counter);
  if (ret == FALSE) {
    fprintf(stderr, "Could not retrieve counter\n");
    abort();
  }

  return (counter.QuadPart * 1000000) / frequency.QuadPart;
}