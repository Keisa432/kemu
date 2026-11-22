#ifndef KEMU_DISPLAY_H
#define KEMU_DISPLAY_H

#ifdef __cplusplus
extern "C" {
#endif

#define KEMU_DISPLAY_TERMINAL 1

typedef struct kemu_display_s kemu_display_t;

kemu_display_t* kemu_display_new(int type, unsigned width, unsigned height);
void kemu_display_destroy(kemu_display_t* display);
int kemu_display_pixel_set(kemu_display_t* display, unsigned x, unsigned y,
                           unsigned pixel);
int kemu_display_pixel_get(kemu_display_t* display, unsigned x, unsigned y,
                           unsigned* pixel);
int kemu_display_clear(kemu_display_t* display);
int kemu_display_update(kemu_display_t* display);

#ifdef __cplusplus
}
#endif

#endif  // KEMU_DISPLAY_H