#ifndef KEMU_CHIP8_H
#define KEMU_CHIP8_H

#include <stdint.h>

#include "kemu_display.h"
#include "kemu_hmi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define KEMU_CHIP8_RAM_SIZE 4096
#define KEMU_CHIP8_RAM_OFF 0x200

#define KEMU_CHIP8_FONT_OFF 0x050
#define KEMU_CHIP8_FONT_SIZE 5

#define KEMU_CHIP8_REG_CNT 16
#define KEMU_CHIP8_FLAG_REG 0x0F

#define KEMU_CHIP8_STACK_SZ 32

#define KEMU_CHIP8_OP_CNT 16

#define KEMU_CHIP8_QUIRK_SHIFT \
  (1 << 0) /* if set writes VY to VX before shifting */

typedef struct kemu_chip8_s kemu_chip8_t;
typedef void (*kemu_chip8_op_t)(kemu_chip8_t*, uint16_t);

struct kemu_chip8_s {
  uint8_t quirk;                    /* CHIP-8 quirks */
  uint8_t ram[KEMU_CHIP8_RAM_SIZE]; /* RAM of emulator */
  uint16_t i;                       /* index register  */
  uint8_t v[KEMU_CHIP8_REG_CNT];    /* general purpose registers*/
  uint8_t delay_timer;
  uint8_t sound_timer;
  uint16_t pc; /* program counter */
  uint16_t stack[KEMU_CHIP8_STACK_SZ];
  uint8_t sp;
  kemu_chip8_op_t* ops;
  kemu_display_t* display;
  kemu_hmi_t* hmi;
  const char* rom_path;
};

int kemu_chip8_init(kemu_chip8_t* chip, kemu_display_t* display,
                    kemu_hmi_t* hmi, const char* rom_path);
int kemu_chip8_run(kemu_chip8_t* chip);

#ifdef __cplusplus
}
#endif

#endif  // KEMU_CHIP8_H