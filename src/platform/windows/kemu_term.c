#include <stdio.h>
#include <windows.h>

#include "kemu_platform.h"

struct kemu_term_s {
  DWORD originalMode;
};

kemu_term_t* kemu_term_init(void) {
  DWORD newMode;
  HANDLE hStdin;
  kemu_term_t* new = calloc(1, sizeof(*new));

  if (!new) {
    return NULL;
  }

  hStdin = GetStdHandle(STD_INPUT_HANDLE);
  if (!hStdin) {
    fprintf(stderr, "could not get stdin handle.\n");
    goto l_error;
  }

  if (!GetConsoleMode(hStdin, &new->originalMode)) {
    fprintf(stderr, "stdin is not a console (likely redirected/piped).\n");
    goto l_error;
  }

  newMode = new->originalMode;
  newMode &=
      ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT);  // Don't print typed characters
                                                 // disable line buffering
  if (!SetConsoleMode(hStdin, newMode)) {
    fprintf(stderr, "could not set new stdin mode.\n");
    goto l_restore;
  }

  return new;

l_restore:
  SetConsoleMode(hStdin, new->originalMode);
l_error:
  free(new);
  return NULL;
}

void kemu_term_shutdown(kemu_term_t* t) {
  if (!t) {
    return;
  }

  HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
  if (!hStdin) {
    return;
  }

  SetConsoleMode(hStdin, t->originalMode);
  free(t);
  return;
}