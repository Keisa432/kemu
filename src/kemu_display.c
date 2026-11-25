#include <stdlib.h>
#include <stdio.h>

#include "kemu_display.h"
#include "kemu_display_ctx.h"

kemu_display_t* kemu_display_new(int type, unsigned width, unsigned height) {
  switch (type) {
    case KEMU_DISPLAY_TERMINAL:
      return kemu_display_terminal_new(width, height);
      break;
    default:
      fprintf(stderr, "Unknown display type %d\n", type);
      break;
  }
  return NULL;
}

void kemu_display_destroy(kemu_display_t* display) {
  if (!display) {
    return;
  }
  return display->ops->destroy(display);
}

int kemu_display_pixel_set(kemu_display_t* display, unsigned x, unsigned y,
                           unsigned pixel) {
  if (!display) {
    return -1;
  }
  return display->ops->set_pixel(display, x, y, pixel);
}

int kemu_display_pixel_get(kemu_display_t* display, unsigned x, unsigned y,
                           unsigned* pixel) {
  if (!display) {
    return -1;
  }
  return display->ops->get_pixel(display, x, y, pixel);
}

int kemu_display_clear(kemu_display_t* display) {
  if (!display) {
    return -1;
  }
  return display->ops->clear(display);
}

int kemu_display_update(kemu_display_t* display) {
  if (!display) {
    return -1;
  }
  return display->ops->update(display);
}
