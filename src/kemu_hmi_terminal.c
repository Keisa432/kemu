#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>

#include "kemu_hmi.h"
#include "kemu_hmi_ctx.h"

#define KEMU_HMI_KITTY_CSI "\x1b\x5b"
#define KEMU_HMI_KITTY_QUERY KEMU_HMI_KITTY_CSI "?u"
#define KEMU_HMI_KITTY_ON KEMU_HMI_KITTY_CSI ">11u"
#define KEMU_HMI_KITTY_OFF KEMU_HMI_KITTY_CSI "<u"

typedef struct kemu_hmi_terminal_s {
  kemu_hmi_t base;
  struct termios saved;
  uint8_t buf[128];
  size_t off;
  uint8_t flags;
} kemu_hmi_terminal_t;

typedef struct kemu_hmi_key_s {
  int key;
  int event;
  int modifier;
} kemu_hmi_key_t;

/* Kitty helpers
 **************************************************************/

static int kemu_hmi_terminal_kitty_detect(void) {
  char buf[256] = {0};
  size_t read_len = 0;
  int supported = 0;
  struct pollfd pfd = {.fd = STDIN_FILENO, .events = POLLIN};

  write(STDOUT_FILENO, KEMU_HMI_KITTY_QUERY, sizeof(KEMU_HMI_KITTY_QUERY) - 1);

  while (read_len < (sizeof(buf) - 1) && (poll(&pfd, 1, 200) > 0)) {
    size_t b = read(STDIN_FILENO, buf, (sizeof(buf) - 1) - read_len);
    if (b <= 0) {
      break;
    }
    read_len += b;
    if (strstr(buf, KEMU_HMI_KITTY_CSI "?") && strchr(buf, 'u')) {
      supported = 1;
    }
  }

  return supported;
}

static int kemu_hmi_terminal_kitty_on(void) {
  return write(STDOUT_FILENO, KEMU_HMI_KITTY_ON,
               (sizeof(KEMU_HMI_KITTY_ON) - 1));
}

static int kemu_hmi_terminal_kitty_off(void) {
  return write(STDOUT_FILENO, KEMU_HMI_KITTY_OFF,
               (sizeof(KEMU_HMI_KITTY_OFF) - 1));
}
/* Key parsing ****************************************************************/

#define kemu_hmi_key_to_idx(_k) \
  (char)(_k) == 'x'   ? 0       \
  : (char)(_k) == '1' ? 1       \
  : (char)(_k) == '2' ? 2       \
  : (char)(_k) == '3' ? 3       \
  : (char)(_k) == 'q' ? 4       \
  : (char)(_k) == 'w' ? 5       \
  : (char)(_k) == 'e' ? 6       \
  : (char)(_k) == 'a' ? 7       \
  : (char)(_k) == 's' ? 8       \
  : (char)(_k) == 'd' ? 9       \
  : (char)(_k) == 'y' ? 10      \
  : (char)(_k) == 'c' ? 11      \
  : (char)(_k) == '4' ? 12      \
  : (char)(_k) == 'r' ? 13      \
  : (char)(_k) == 'f' ? 14      \
  : (char)(_k) == 'v' ? 15      \
                      : -1

void kemu_hmi_terminal_key_parse(kemu_hmi_terminal_t* h, uint8_t* buf,
                                 size_t len) {
  uint8_t tmp[32] = {0};
  char* p = NULL;
  int key = 0;
  int event = 1;    /* pressed */
  int modifier = 1; /* none */

  (void)modifier;

  memcpy(tmp, buf, len);
  p = (char*)tmp;
  key = strtol(p, (char**)&p, 10);
  if (*p == ';') {
    modifier = strtol((p + 1), (char**)&p, 10);
    if (*p == ':') {
      event = strtol((p + 1), (char**)&p, 10);
    }
  }
  int idx = kemu_hmi_key_to_idx(key);
  if (idx == -1) {
    return;
  }

  /*ctrl pressed set system actions */
  if((modifier - 1) == 4) {
    if(key == 'r') {
      h->flags |= KEMU_HMI_CMD_RELOAD;
    } else if (key == 'c') {
      h->flags |= KEMU_HMI_CMD_END;
    }
  }

  if (event == 1) {
    h->base.keys[idx] = 1;
  } else if (event == 3) {
    h->base.keys[idx] = 0;
  }
  return;
}

/* Ops ************************************************************************/

static void kemu_hmi_terminal_destory(kemu_hmi_t* hmi) {
  kemu_hmi_terminal_t* h = container_of(hmi, kemu_hmi_terminal_t, base);
  int rc = 0;

  rc = kemu_hmi_terminal_kitty_off();
  if (rc < 0) {
    fprintf(stderr, "Could not disable kitty mode %d (%s)\n", rc, strerror(rc));
  }

  rc = tcsetattr(STDIN_FILENO, TCSAFLUSH, &h->saved);
  if (rc != 0) {
    rc = errno;
    fprintf(stderr, "Could not restore terminal attributes %d (%s)\n", rc,
            strerror(rc));
  }

  free(h);
  return;
}

static int kemu_hmi_terminal_poll(kemu_hmi_t* hmi) {
  kemu_hmi_terminal_t* h = container_of(hmi, kemu_hmi_terminal_t, base);
  size_t b =
      read(STDIN_FILENO, h->buf + h->off, ((sizeof(h->buf) - 1) - h->off));
  h->off += b;

  size_t parsed = 0;
  while (parsed < h->off) {
    if ((parsed + 2) >= h->off) {
      break;
    }

    if (h->buf[parsed] != 0x1b && h->buf[parsed + 1] != 0x5b) {
      parsed += 2;
      continue;
    }
    size_t start = (parsed + 2);
    while (start < h->off && (h->buf[start] != 'u')) {
      start++;
    }
    if (start >= h->off) {
      break;
    }

    kemu_hmi_terminal_key_parse(h, (h->buf + parsed + 2),
                                (start - (parsed + 2)));
    parsed = (start + 1);
  }
  memmove(h->buf, (h->buf + parsed), (h->off - parsed));
  h->off -= parsed;

  return 0;
}

static int kemu_hmi_terminal_key_pressed(kemu_hmi_t* hmi, uint8_t key) {
  return (hmi->keys[(key)] == 1) ? 1 : 0;
}

static int kemu_hmi_terminal_cmd_keys_get(kemu_hmi_t* hmi) {
  kemu_hmi_terminal_t* h = container_of(hmi, kemu_hmi_terminal_t, base);
  int cmd = h->flags;
  h->flags = 0;
  return cmd;
}

static kemu_hmi_ops_t ops = {
    .destory = kemu_hmi_terminal_destory,
    .poll = kemu_hmi_terminal_poll,
    .key_pressed = kemu_hmi_terminal_key_pressed,
    .cmd_keys_get = kemu_hmi_terminal_cmd_keys_get,
};

/* Public API *****************************************************************/

kemu_hmi_t* kemu_hmi_terminal_new(void) {
  int rc = 0;
  struct termios new;

  kemu_hmi_terminal_t* hmi = calloc(1, sizeof(*hmi));
  if (!hmi) {
    goto l_error;
  }

  /* save current terminal settings to restore on shutdown */
  rc = tcgetattr(STDIN_FILENO, &hmi->saved);
  if (rc != 0) {
    rc = errno;
    fprintf(stderr, "Could no retrieve terminal attributes %d (%s)", rc,
            strerror(rc));
    goto l_error;
  }

  /* setup terminal, non canonical, do not display echo */
  new = hmi->saved;
  new.c_lflag &= ~(ICANON | ECHO);
  new.c_cc[VMIN] = 0;
  new.c_cc[VTIME] = 0;
  rc = tcsetattr(STDIN_FILENO, TCSAFLUSH, &new);
  if (rc != 0) {
    rc = errno;
    fprintf(stderr, "Could no set terminal attributes %d (%s)", rc,
            strerror(rc));
    goto l_error;
  }

  hmi->base.ops = &ops;
  if (!kemu_hmi_terminal_kitty_detect()) {
    goto l_error;
  }

  rc = kemu_hmi_terminal_kitty_on();
  if (rc < 0) {
    fprintf(stderr, "Failed to enabled kitty mode %d (%s)", rc, strerror(rc));
    rc = errno;
    goto l_error;
  }

  return &hmi->base;

l_error:
  if (hmi) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &hmi->saved);
    free(hmi);
  }
  return NULL;
}