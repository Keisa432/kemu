#ifndef KEMU_HMI_H
#define KEMU_HMI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define KEMU_HMI_TERMINAL 1
#define KEMU_HMI_KEY_CNT 16

#define KEMU_HMI_CMD_RELOAD 0x0001
#define KEMU_HMI_CMD_END    0x0002

typedef struct kemu_hmi_s kemu_hmi_t;

kemu_hmi_t* kemu_hmi_new(int type);
void kemu_hmi_destory(kemu_hmi_t* hmi);
int kemu_hmi_poll(kemu_hmi_t* hmi);
int kemu_hmi_key_pressed(kemu_hmi_t* hmi, uint8_t key);
int kemu_hmi_cmd_keys_get(kemu_hmi_t* hmi);

#ifdef __cplusplus
}
#endif

#endif  // KEMU_HMI_H