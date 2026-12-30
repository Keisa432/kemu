#include <stdio.h>
#include <termios.h>
#include <unistd.h>

#include "kemu_platform.h"

struct kemu_term_s {
  struct termios saved;
};

kemu_term_t* kemu_term_init(void) {
  int rc = 0;
  struct termios new;
  kemu_term_t* t = calloc(1, sizeof(*t));

  if(!t) {
    return NULL;
  }

  /* save current terminal settings to restore on shutdown */
  rc = tcgetattr(STDIN_FILENO, &t->saved);
  if (rc != 0) {
    rc = errno;
    fprintf(stderr, "Could no retrieve terminal attributes %d (%s)", rc,
            strerror(rc));
    goto l_error;
  }

  /* setup terminal, non canonical, do not display echo */
  new = t->saved;
  new.c_lflag &= ~(ICANON | ECHO);
  new.c_cc[VMIN] = 0;
  new.c_cc[VTIME] = 0;
  rc = tcsetattr(STDIN_FILENO, TCSAFLUSH, &new);
  if (rc != 0) {
    rc = errno;
    fprintf(stderr, "Could no set terminal attributes %d (%s)", rc,
            strerror(rc));
    goto l_restore;
  }

  return t;

l_restore:
  tcsetattr(STDIN_FILENO, TCSAFLUSH, &t->saved);
l_error:
  free(t);
  return NULL;
}

void kemu_term_shutdown(kemu_term_t* t) {
  int rc = 0;

  if (!t) {
    return;
  }
 
  rc = tcsetattr(STDIN_FILENO, TCSAFLUSH, &t->saved);
  if (rc != 0) {
    rc = errno;
    fprintf(stderr, "Could not restore terminal attributes %d (%s)\n", rc,
            strerror(rc));
  }
  free(t);
}