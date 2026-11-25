#include <stdarg.h>
#include <stdio.h>
#include <termios.h>

#include "kemu_hmi_ctx.h"

typedef struct kemu_hmi_terminal_s {
  kemu_hmi_t base;
  struct termios saved;
} kemu_hmi_terminal_t;

/* Kitty helpers **************************************************************/

/* Ops ************************************************************************/

static void kemu_hmi_terminal_destory(kemu_hmi_t* hmi) {
  // TODO restore termios
  // TODO disable kitty
  TODO("kemu_hmi_terminal_destory");
  free(hmi);
}

static int kemu_hmi_terminal_poll(kemu_hmi_t* hmi) {
  (void)hmi;
  TODO("kemu_hmi_terminal_poll");
  return 0;
}

static int kemu_hmi_terminal_key_pressed(kemu_hmi_t* hmi, uint8_t key) {
  (void)hmi;
  (void)key;
  TODO("kemu_hmi_terminal_key_pressed");
  return 0;
}

static kemu_hmi_ops_t ops = {
    .destory = kemu_hmi_terminal_destory,
    .poll = kemu_hmi_terminal_poll,
    .key_pressed = kemu_hmi_terminal_key_pressed,
};

/* Public API *****************************************************************/

kemu_hmi_t* kemu_hmi_terminal_new(void) {
  // TODO save termios of stdin
  // TODO detect kitty

  return NULL;
}
/*
use kitty protcol

#define ESC "\033"
#define KITTY_ON   ESC "[>11u"
#define KITTY_OFF  ESC "[<u"
#define KITTY_QRY  ESC "[?u" ESC "[c"

write(STDOUT_FILENO, KITTY_ON, sizeof KITTY_ON - 1);


setup termios
struct termios t = orig;
t.c_lflag &= ~(ICANON | ECHO);  // no line buffering, no echo
t.c_cc[VMIN]  = 0;              // read() returns immediately...
t.c_cc[VTIME] = 0;              // ...even with no data
tcsetattr(STDIN_FILENO, TCSAFLUSH, &t);
*/