#ifndef KEMU_DISPLAY_CTX_H
#define KEMU_DISPLAY_CTX_H

#include <stdint.h>
#include <stdlib.h>

#include "kemu_common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct kemu_display_ops_s kemu_display_ops_t;
typedef struct kemu_display_s kemu_display_t;

struct kemu_display_ops_s {
  void (*destroy)(kemu_display_t* display);
  int (*clear)(kemu_display_t* display);
  int (*update)(kemu_display_t* display);
  int (*set_pixel)(kemu_display_t* display, unsigned x, unsigned y,
                   unsigned pixel);
  int (*get_pixel)(kemu_display_t* display, unsigned x, unsigned y,
                    unsigned* pixel);
};

struct kemu_display_s {
  int type;
  unsigned width;
  unsigned height;
  uint8_t* buffer;
  kemu_display_ops_t* ops;
};

kemu_display_t* kemu_display_terminal_new(unsigned width, unsigned height);

#ifdef __cplusplus
}
#endif

#endif  // KEMU_DISPLAY_CTX_H