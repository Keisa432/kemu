#ifndef KEMU_HMI_CTX_H
#define KEMU_HMI_CTX_H

#include <stdint.h>

#include "kemu_common.h"
#include "kemu_hmi.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct kemu_hmi_s kemu_hmi_t;
typedef struct kemu_hmi_ops_s kemu_hmi_ops_t;

struct kemu_hmi_s {
  int type;
  uint8_t keys[KEMU_HMI_KEY_CNT]; /* keys, index corresponds to key code*/
  kemu_hmi_ops_t* ops;
};

struct kemu_hmi_ops_s {
  void (*destory)(kemu_hmi_t* hmi);
  int (*poll)(kemu_hmi_t* hmi);
  int (*key_pressed)(kemu_hmi_t* hmi, uint8_t key);
  int (*cmd_keys_get)(kemu_hmi_t* hmi);
};

kemu_hmi_t* kemu_hmi_terminal_new(void);

#ifdef __cplusplus
}
#endif

#endif  // KEMU_HMI_CTX_H