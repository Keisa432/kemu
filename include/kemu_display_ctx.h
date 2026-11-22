#ifndef KEMU_DISPLAY_CTX_H
#define KEMU_DISPLAY_CTX_H

#include <stdint.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

#define container_of(_p, _t, _m) \
  (_t*)((void*)_p - offsetof(_t, _m))

typedef struct kemu_display_ops_s* kemu_display_ops_t;

typedef struct kemu_display_s {
  int type;
  unsigned width;
  unsigned height;
  uint8_t* buffer;
  kemu_display_ops_t ops;
} kemu_display_t;

struct kemu_display_ops_s {
  void (*destroy)(kemu_display_t* display);
  int (*clear)(kemu_display_t* display);
  int (*update)(kemu_display_t* display);
  int (*set_pixel)(kemu_display_t* display, unsigned x, unsigned y,
                   unsigned pixel);
  int (*get_pixel)(kemu_display_t* display, unsigned x, unsigned y,
                    unsigned* pixel);
};

kemu_display_t* kemu_display_terminal_new(unsigned width, unsigned height);

#ifdef __cplusplus
}
#endif

#endif  // KEMU_DISPLAY_CTX_H