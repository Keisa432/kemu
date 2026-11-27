#include "kemu_hmi.h"

#include <stdio.h>
#include <stdlib.h>

#include "kemu_hmi_ctx.h"

kemu_hmi_t* kemu_hmi_new(int type) {
  switch (type) {
    case KEMU_HMI_TERMINAL:
      return kemu_hmi_terminal_new();
      break;
    default:
      fprintf(stderr, "Unknown HMI type %d\n", type);
      break;
  }

  return NULL;
}

void kemu_hmi_destory(kemu_hmi_t* hmi) {
  if (!hmi) {
    return;
  }
  hmi->ops->destory(hmi);
}

int kemu_hmi_poll(kemu_hmi_t* hmi) {
  if (!hmi) {
    return -1;
  }

  return hmi->ops->poll(hmi);
}

int kemu_hmi_key_pressed(kemu_hmi_t* hmi, uint8_t key) {
  if (!hmi) {
    return -1;
  }

  return hmi->ops->key_pressed(hmi, key);
}

int kemu_hmi_cmd_keys_get(kemu_hmi_t* hmi) {
  if(!hmi) {
    return -1;
  } 

  return hmi->ops->cmd_keys_get(hmi);
}