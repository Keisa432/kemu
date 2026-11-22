#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "kemu_display_ctx.h"

#define KEMU_TERMINAL_WIDTH_SCALE 2

#define TODO(_s)                                  \
  do {                                            \
    fprintf(stderr, "TODO: %s:%s", __FILE__, _s); \
    abort();                                      \
  } while (0)

typedef struct kemu_display_terminal_s {
  kemu_display_t base;
  unsigned char pixel;
  size_t buffer_sz;
} kemu_display_terminal_t;

static void kemu_display_terminal_reset(void) {
  printf("\033[2J\033[3J\033[H");
  fflush(stdout);
}

void kemu_display_terminal_destroy(kemu_display_t* display) { free(display); }

int kemu_display_terminal_clear(kemu_display_t* display) {
  if (!display) {
    return -1;
  }

  for (unsigned i = 0; i < display->height; i++) {
    size_t off = ((display->width * KEMU_TERMINAL_WIDTH_SCALE) + 1) * i;
    memset(display->buffer + off, ' ',
           (display->width * KEMU_TERMINAL_WIDTH_SCALE));
  }
  return 0;
}

int kemu_display_terminal_pixel_set(kemu_display_t* display, unsigned x,
                                    unsigned y, unsigned p) {
  if (!display || (x >= display->width) || (y >= display->height)) {
    return -1;
  }
  kemu_display_terminal_t* d =
      container_of(display, kemu_display_terminal_t, base);
  size_t off = (x * KEMU_TERMINAL_WIDTH_SCALE) +
               ((d->base.width * KEMU_TERMINAL_WIDTH_SCALE) + 1) * y;
  if (p == 0) {
    d->base.buffer[off] = ' ';
    d->base.buffer[off + 1] = ' ';
  } else {
    d->base.buffer[off] = d->pixel;
    d->base.buffer[off + 1] = d->pixel;
  }

  return 0;
}

int kemu_display_terminal_pixel_get(kemu_display_t* display, unsigned x,
                                    unsigned y, unsigned* p) {
  if (!display || (x >= display->width) || (y >= display->height)) {
    return -1;
  }
  kemu_display_terminal_t* d =
      container_of(display, kemu_display_terminal_t, base);
  size_t off = (x * KEMU_TERMINAL_WIDTH_SCALE) +
               ((d->base.width * KEMU_TERMINAL_WIDTH_SCALE) + 1) * y;

  if (d->base.buffer[off] == d->pixel) {
    *p = 1;
  } else {
    *p = 0;
  }

  return 0;
}

int kemu_display_terminal_update(kemu_display_t* display) {
  kemu_display_terminal_t* d =
      container_of(display, kemu_display_terminal_t, base);

  kemu_display_terminal_reset();
  printf("%.*s\n", (int)d->buffer_sz, d->base.buffer);

  return 0;
}

static struct kemu_display_ops_s ops = {
    .destroy = kemu_display_terminal_destroy,
    .clear = kemu_display_terminal_clear,
    .set_pixel = kemu_display_terminal_pixel_set,
    .get_pixel = kemu_display_terminal_pixel_get,
    .update = kemu_display_terminal_update,
};

kemu_display_t* kemu_display_terminal_new(unsigned width, unsigned height) {
  kemu_display_terminal_t* display = NULL;
  size_t pixel_cnt = 0;
  size_t off = 0;

  pixel_cnt = ((width * KEMU_TERMINAL_WIDTH_SCALE) + 1) * height;

  display = calloc(1, sizeof(*display) + pixel_cnt);
  if (!display) {
    return NULL;
  }
  display->base.width = width;
  display->base.height = height;

  display->base.buffer = (uint8_t*)display + sizeof(*display);
  for (unsigned i = 1; i <= height; i++) {
    off += (width * KEMU_TERMINAL_WIDTH_SCALE);
    display->base.buffer[off] = '\n';
    off++;
  }
  display->base.ops = &ops;

  display->pixel = '#';
  display->buffer_sz = pixel_cnt;

  return &display->base;
}
