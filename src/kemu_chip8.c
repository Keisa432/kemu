#include "kemu_chip8.h"

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define KEMU_CHIP8_INST_PER_FRAME 12

static uint8_t ram_fonts[] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0,  // 0
    0x20, 0x60, 0x20, 0x20, 0x70,  // 1
    0xF0, 0x10, 0xF0, 0x80, 0xF0,  // 2
    0xF0, 0x10, 0xF0, 0x10, 0xF0,  // 3
    0x90, 0x90, 0xF0, 0x10, 0x10,  // 4
    0xF0, 0x80, 0xF0, 0x10, 0xF0,  // 5
    0xF0, 0x80, 0xF0, 0x90, 0xF0,  // 6
    0xF0, 0x10, 0x20, 0x40, 0x40,  // 7
    0xF0, 0x90, 0xF0, 0x90, 0xF0,  // 8
    0xF0, 0x90, 0xF0, 0x10, 0xF0,  // 9
    0xF0, 0x90, 0xF0, 0x90, 0x90,  // A
    0xE0, 0x90, 0xE0, 0x90, 0xE0,  // B
    0xF0, 0x80, 0x80, 0x80, 0xF0,  // C
    0xE0, 0x90, 0x90, 0x90, 0xE0,  // D
    0xF0, 0x80, 0xF0, 0x80, 0xF0,  // E
    0xF0, 0x80, 0xF0, 0x80, 0x80   // F

};

static sig_atomic_t g_kemu_end = 0;

/* Signal handler ************************************************************/

static void handle_signal(int sig) {
  (void)sig;
  g_kemu_end = 1;
}

/* Time helper ***************************************************************/

#define kemu_chip8_time_get(_ts)                       \
  do {                                                 \
    if (clock_gettime(CLOCK_MONOTONIC, (_ts)) == -1) { \
      fprintf(stderr, "Could not get time");           \
      abort();                                         \
    }                                                  \
  } while (0)

/* instruction decoding ******************************************************/

#define kemu_chip8_fetch(_r) \
  (uint16_t)(((uint16_t)*(_r) << 8) | ((uint16_t)*(_r + 1)))

#define kemu_chip8_itype(_i) (uint8_t)(((_i) & 0xF000) >> 12)

#define kemu_chip8_get_X(_i) (uint8_t)(((_i) & 0x0F00) >> 8)

#define kemu_chip8_get_Y(_i) (uint8_t)(((_i) & 0x00F0) >> 4)

#define kemu_chip8_imm_4(_i) (uint8_t)((_i) & 0x000F)

#define kemu_chip8_imm_8(_i) (uint8_t)((_i) & 0x00FF)

#define kemu_chip8_imm_12(_i) (uint16_t)((_i) & 0x0FFF)

/* instructions **************************************************************/

static void kemu_chip8_op_not_impl(kemu_chip8_t* chip, uint16_t i) {
  (void)chip;
  fprintf(stderr, "%s: Unknown instruction %u\n", __FILE__, i);
  abort();
}

static void kemu_chip8_op_code_0(kemu_chip8_t* chip, uint16_t i) {
  if (i == 0x00e0) {
    kemu_display_clear(chip->display);
  } else if (i == 0x00ee) {
    chip->pc = chip->stack[--chip->sp];
  }
}

static void kemu_chip8_op_code_1(kemu_chip8_t* chip, uint16_t i) {
  chip->pc = kemu_chip8_imm_12(i);
}

static void kemu_chip8_op_code_2(kemu_chip8_t* chip, uint16_t i) {
  chip->stack[chip->sp++] = chip->pc;
  chip->pc = kemu_chip8_imm_12(i);
}

static void kemu_chip8_op_code_3(kemu_chip8_t* chip, uint16_t i) {
  if (chip->v[kemu_chip8_get_X(i)] == kemu_chip8_imm_8(i)) {
    chip->pc += 2;
  }
}

static void kemu_chip8_op_code_4(kemu_chip8_t* chip, uint16_t i) {
  if (chip->v[kemu_chip8_get_X(i)] != kemu_chip8_imm_8(i)) {
    chip->pc += 2;
  }
}

static void kemu_chip8_op_code_5(kemu_chip8_t* chip, uint16_t i) {
  if (chip->v[kemu_chip8_get_X(i)] == chip->v[kemu_chip8_get_Y(i)]) {
    chip->pc += 2;
  }
}

static void kemu_chip8_op_code_6(kemu_chip8_t* chip, uint16_t i) {
  chip->v[kemu_chip8_get_X(i)] = kemu_chip8_imm_8(i);
}

static void kemu_chip8_op_code_7(kemu_chip8_t* chip, uint16_t i) {
  chip->v[kemu_chip8_get_X(i)] += kemu_chip8_imm_8(i);
}

static void kemu_chip8_op_code_8(kemu_chip8_t* chip, uint16_t i) {
  switch (kemu_chip8_imm_4(i)) {
    case 0:
      chip->v[kemu_chip8_get_X(i)] = chip->v[kemu_chip8_get_Y(i)];
      break;
    case 1:
      chip->v[kemu_chip8_get_X(i)] |= chip->v[kemu_chip8_get_Y(i)];
      break;
    case 2:
      chip->v[kemu_chip8_get_X(i)] &= chip->v[kemu_chip8_get_Y(i)];
      break;
    case 3:
      chip->v[kemu_chip8_get_X(i)] ^= chip->v[kemu_chip8_get_Y(i)];
      break;
    case 4: {
      uint8_t x = chip->v[kemu_chip8_get_X(i)];
      uint8_t y = chip->v[kemu_chip8_get_Y(i)];
      chip->v[kemu_chip8_get_X(i)] = x + y;
      if (y > (255 - x)) {
        chip->v[KEMU_CHIP8_FLAG_REG] = 1;
      } else {
        chip->v[KEMU_CHIP8_FLAG_REG] = 0;
      }
    } break;
    case 5: {
      uint8_t x = chip->v[kemu_chip8_get_X(i)];
      uint8_t y = chip->v[kemu_chip8_get_Y(i)];
      chip->v[kemu_chip8_get_X(i)] = x - y;
      if (x >= y) {
        chip->v[KEMU_CHIP8_FLAG_REG] = 1;
      } else {
        chip->v[KEMU_CHIP8_FLAG_REG] = 0;
      }
    } break;
    case 6: {
      if (chip->quirk & KEMU_CHIP8_QUIRK_SHIFT) {
        chip->v[kemu_chip8_get_X(i)] = chip->v[kemu_chip8_get_Y(i)];
      }
      uint8_t carry = (chip->v[kemu_chip8_get_X(i)] & 0x01);
      chip->v[kemu_chip8_get_X(i)] >>= 1;
      chip->v[KEMU_CHIP8_FLAG_REG] = carry;
    } break;
    case 7: {
      uint8_t x = chip->v[kemu_chip8_get_X(i)];
      uint8_t y = chip->v[kemu_chip8_get_Y(i)];
      chip->v[kemu_chip8_get_X(i)] = y - x;
      if (x <= y) {
        chip->v[KEMU_CHIP8_FLAG_REG] = 1;
      } else {
        chip->v[KEMU_CHIP8_FLAG_REG] = 0;
      }
    } break;
    case 14: {
      if (chip->quirk & KEMU_CHIP8_QUIRK_SHIFT) {
        chip->v[kemu_chip8_get_X(i)] = chip->v[kemu_chip8_get_Y(i)];
      }
      uint8_t carry = ((chip->v[kemu_chip8_get_X(i)] & 0x80) >> 7);
      chip->v[kemu_chip8_get_X(i)] <<= 1;
      chip->v[KEMU_CHIP8_FLAG_REG] = carry;
    } break;
    default:
      kemu_chip8_op_not_impl(chip, i);
      break;
  }
}

static void kemu_chip8_op_code_9(kemu_chip8_t* chip, uint16_t i) {
  if (chip->v[kemu_chip8_get_X(i)] != chip->v[kemu_chip8_get_Y(i)]) {
    chip->pc += 2;
  }
}

static void kemu_chip8_op_code_A(kemu_chip8_t* chip, uint16_t i) {
  chip->i = kemu_chip8_imm_12(i);
}

static void kemu_chip8_op_code_C(kemu_chip8_t* chip, uint16_t i) {
  chip->v[kemu_chip8_get_X(i)] = (uint8_t)(rand() & kemu_chip8_imm_8(i));
}

static void kemu_chip8_op_code_B(kemu_chip8_t* chip, uint16_t i) {
  chip->pc = chip->v[0] + kemu_chip8_imm_12(i);
}


static void kemu_chip8_op_code_D(kemu_chip8_t* chip, uint16_t i) {
  unsigned x = chip->v[kemu_chip8_get_X(i)] % 63;
  unsigned y = chip->v[kemu_chip8_get_Y(i)] % 31;
  unsigned n = kemu_chip8_imm_4(i);

  chip->v[KEMU_CHIP8_FLAG_REG] = 0;
  for (unsigned k = 0; k < n; k++) {
    uint8_t s = chip->ram[chip->i + k];
    for (int j = 7; j >= 0; j--) {
      unsigned pixel = ((s >> j) & 0x01);
      unsigned curr;
      if (kemu_display_pixel_get(chip->display, x + (7 - j), y, &curr) != 0) {
        break;
      }
      if (curr && pixel) {
        pixel = 0;
        chip->v[KEMU_CHIP8_FLAG_REG] = 1;
      }
      if (kemu_display_pixel_set(chip->display, x + (7 - j), y, pixel) != 0) {
        break;
      }
    }
    y++;
  }
}

static void kemu_chip8_op_code_E(kemu_chip8_t* chip, uint16_t i) {
  switch (kemu_chip8_imm_8(i)) {
    case 0x9e:
      if (kemu_hmi_key_pressed(chip->hmi, chip->v[kemu_chip8_get_X(i)])) {
        chip->pc += 2;
      }
      break;
    case 0xa1:
      if (!kemu_hmi_key_pressed(chip->hmi, chip->v[kemu_chip8_get_X(i)])) {
        chip->pc += 2;
      }
      break;
    default:
      kemu_chip8_op_not_impl(chip, i);
      break;
  }
}

static void kemu_chip8_op_code_F(kemu_chip8_t* chip, uint16_t i) {
  switch (kemu_chip8_imm_8(i)) {
    case 0x07:
      chip->v[kemu_chip8_get_X(i)] = chip->delay_timer;
      break;
    case 0x15:
      chip->delay_timer = chip->v[kemu_chip8_get_X(i)];
      break;
    case 0x18:
      chip->sound_timer = chip->v[kemu_chip8_get_X(i)];
      break;
    case 0x1e:
      chip->i += chip->v[kemu_chip8_get_X(i)];
      break;
    case 0x29:
      chip->i = KEMU_CHIP8_FONT_OFF +
                (chip->v[kemu_chip8_get_X(i)] * KEMU_CHIP8_FONT_SIZE);
      break;
    case 0x33: {
      uint8_t x = chip->v[kemu_chip8_get_X(i)];
      int8_t off = 2;
      do {
        chip->ram[chip->i + off] = x % 10;
        x /= 10;
        off--;
      } while ((off >= 0));
    } break;
    case 0x55: {
      uint8_t x = kemu_chip8_get_X(i);
      for (uint8_t idx = 0; idx <= x; idx++) {
        chip->ram[(chip->i + idx)] = chip->v[idx];
      }
    } break;
    case 0x65: {
      uint8_t x = kemu_chip8_get_X(i);
      for (uint8_t idx = 0; idx <= x; idx++) {
        chip->v[idx] = chip->ram[(chip->i + idx)];
      }
    } break;
    case 0x0a: {
      int found = 0;
      for (int j = 0; j < KEMU_HMI_KEY_CNT; j++) {
        if (kemu_hmi_key_pressed(chip->hmi, j)) {
          chip->v[kemu_chip8_get_X(i)] = (j + 1);
          found = 1;
          break;
        }
      }
      if (!found) {
        chip->pc -= 2;
      }
    } break;
    default:
      kemu_chip8_op_not_impl(chip, i);
      break;
  }
}

static void kemu_chip8_exec(kemu_chip8_t* chip, uint16_t i) {
  chip->ops[kemu_chip8_itype(i)](chip, i);
}

static kemu_chip8_op_t ops[KEMU_CHIP8_OP_CNT] = {
    kemu_chip8_op_code_0,   /* Clear Screen, Retrun from subroutine*/
    kemu_chip8_op_code_1,   /* Jump */
    kemu_chip8_op_code_2,   /* Call subroutine */
    kemu_chip8_op_code_3,   /* Skip if Vx equal NN */
    kemu_chip8_op_code_4,   /* Skip if Vx not equal NN */
    kemu_chip8_op_code_5,   /* Skip if Vx Vy equal */
    kemu_chip8_op_code_6,   /* Set Vx to NN */
    kemu_chip8_op_code_7,   /* Add */
    kemu_chip8_op_code_8,   /* Logical and arithmetic instructions */
    kemu_chip8_op_code_9,   /* Skip if Vx Vy not equal */
    kemu_chip8_op_code_A,   /* Set index*/
    kemu_chip8_op_code_B, /* Jump with offset */
    kemu_chip8_op_code_C,   /* Random number */
    kemu_chip8_op_code_D,   /* Display */
    kemu_chip8_op_code_E,   /* Skip if key, wait for key */
    kemu_chip8_op_code_F,   /* Timers, Misc */
};

/* Load rom to ram ************************************************************/

static int kemu_chip8_load_rom(kemu_chip8_t* chip, const char* rom_path) {
  int rc = 0;

  if (!chip || !rom_path || rom_path[0] == '\0') {
    return -1;
  }

  FILE* rom = fopen(rom_path, "rb");
  if (!rom) {
    fprintf(stderr, "Failed to open rom %s err %d (%s)", rom_path, errno,
            strerror(errno));
    rc = -1;
    goto l_end;
  }

  size_t max = (KEMU_CHIP8_RAM_SIZE - KEMU_CHIP8_RAM_OFF);
  size_t n = fread((chip->ram + KEMU_CHIP8_RAM_OFF), sizeof(uint8_t), max, rom);
  if (ferror(rom)) {
    fprintf(stderr, "Failed to read from %s\n", rom_path);
    rc = -1;
  } else if (n == 0) {
    fprintf(stderr, "Empty file given: %s\n", rom_path);
    rc = -1;
  } else if (n == max && fgetc(rom) != EOF) {
    fprintf(stderr, "%s too large (max %zu bytes)\n", rom_path, max);
    rc = -1;
  }

l_end:
  if (rom) {
    fclose(rom);
  }
  return rc;
}

/* Timer update ***************************************************************/

static void kemu_chip8_timer_update(kemu_chip8_t* chip) {
  if (!chip) {
    return;
  }

  if (chip->delay_timer > 0) {
    chip->delay_timer--;
  }

  if (chip->sound_timer > 0) {
    chip->sound_timer--;
  }
}

/* Registe Signal *************************************************************/

static int kemu_chip8_register_sig_handler(void) {
  struct sigaction sa;

  sa.sa_handler = handle_signal;
  sigemptyset(&sa.sa_mask);

  /* Wakes up read and other blocking calls with EINTR */
  sa.sa_flags = 0;

  if ((sigaction(SIGINT, &sa, NULL) == -1) ||
      (sigaction(SIGTERM, &sa, NULL) == -1)) {
    fprintf(stderr, "Failed to register signal handler.\n");
    return -1;
  }
  return 0;
}

/* Public API *****************************************************************/

int kemu_chip8_init(kemu_chip8_t* chip, kemu_display_t* display,
                    kemu_hmi_t* hmi, const char* rom_path) {
  int rc = 0;
  if (!chip || !display || !hmi || !rom_path) {
    return -1;
  }

  memset(chip, 0, sizeof(*chip));

  chip->hmi = hmi;
  chip->display = display;
  memcpy(chip->ram + KEMU_CHIP8_FONT_OFF, ram_fonts, sizeof(ram_fonts));

  rc = kemu_chip8_load_rom(chip, rom_path);
  if (rc != 0) {
    goto l_end;
  }
  chip->pc = KEMU_CHIP8_RAM_OFF;
  chip->ops = ops;

  /* starting out with standard CHIP-8 */
  chip->quirk |= KEMU_CHIP8_QUIRK_SHIFT;

  kemu_display_clear(chip->display);

  rc = kemu_chip8_register_sig_handler();
  if (rc != 0) {
    goto l_end;
  }

l_end:
  return rc;
}

int kemu_chip8_run(kemu_chip8_t* chip) {
  unsigned int frame_time = ((1000 * 1000) / 60);

  while (g_kemu_end != 1) {
    struct timespec start, end;

    kemu_chip8_time_get(&start);

    kemu_hmi_poll(chip->hmi);

    for (int i = 0; i < KEMU_CHIP8_INST_PER_FRAME; i++) {
      uint16_t inst = kemu_chip8_fetch(chip->ram + chip->pc);
      chip->pc += 2;
      kemu_chip8_exec(chip, inst);
    }
    kemu_display_update(chip->display);
    kemu_chip8_timer_update(chip);

    kemu_chip8_time_get(&end);
    unsigned int elapsed = ((end.tv_nsec - start.tv_nsec) / 1000);
    if (elapsed < frame_time) {
      usleep((frame_time - elapsed));
    }
  }
  kemu_display_destroy(chip->display);
  kemu_hmi_destory(chip->hmi);
  return 0;
}