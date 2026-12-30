#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <sys/stat.h>

#include "kemu_display.h"
#include "kemu_hmi.h"
#include "kemu_chip8.h"

/* TODO 
 * # Windows Port:
 * - probably need to wrap read(/write) as well as read/write on windows always
 *   linebuffers -> use readFile/writeFile.
 * - For escape sequence support add ENABLE_VIRTUAL_TERMINAL_PROCESSING to terminal
 *   mode otherwise clearing and setting screen wont work. 
 * # General
 * - add SDL support
 * - support super chip and other instrucitons
 * - prevent out of bounds for PC (chip8 address spaces is 12bit -> 16bit variable)
 *   Simulate exception and restart program?
 */

#define KEMU_ARG_TYPE_SHORT 1
#define KEMU_ARG_TYPE_LONG 2

typedef struct kemu_args_s {
  char* path;
  uint32_t frequency;
} kemu_args_t;

/* Args **********************************************************************/

#define KEMU_IS_ARG_LIT(_s, _l) strncmp((_s), (_l), (sizeof(_l) - 1)) == 0

void print_help(void) {
  printf("Help text");
  return;
}

int parse_short_arg(kemu_args_t* args, char* string) {
  (void)args;
  (void)string;
  /* TODO no short args supported yet */
  return -1;
}

int parse_long_arg(kemu_args_t* args, char* string) {
  if (!args || !string) {
    return -1;
  }

  if (KEMU_IS_ARG_LIT(string, "file")) {
    args->path = string + sizeof("file");
    struct stat st;
    if (args->path[0] == '\0' || stat(args->path, &st) != 0) {
      fprintf(stdout, "%s can not be found or is no valid path\n", args->path);
      return -1;
    }
  } else {
    return -1;
  }

  return 0;
}

char* get_arg_string(char* arg, int* type) {
  int off = 0;

  if (!arg || !type) {
    return NULL;
  }

  /* arg must start with - */
  if (arg[0] != '-') {
    return NULL;
  }

  if (arg[1] == '-') {
    *type = KEMU_ARG_TYPE_LONG;
    off = 2;
  } else {
    *type = KEMU_ARG_TYPE_SHORT;
    off = 1;
  }

  return (arg + off);
}

int parse_args(int argc, char** argv, kemu_args_t* args) {
  int rc = 0;

  /* we need atleast the rom path to load */
  if (argc <= 1 || !args) {
    return -1;
  }

  for (int i = 1; i < argc; i++) {
    int arg_type = 0;
    char* arg = NULL;

    if ((arg = get_arg_string(argv[i], &arg_type)) == NULL) {
      return -1;
    }

    if (arg_type == KEMU_ARG_TYPE_LONG) {
      rc = parse_long_arg(args, arg);
    } else {
      rc = parse_short_arg(args, arg);
    }
    if (rc != 0) {
      return rc;
    }
    // TODO long arg
    // TODO short arg -> could be multiple
  }
  return 0;
}

/* main **********************************************************************/

int main(int argc, char** argv) {
  kemu_chip8_t chip = {0};
  kemu_args_t args = {0};

  (void)chip;

  srand((unsigned int )time(NULL));

  if (parse_args(argc, argv, &args) != 0) {
    print_help();
    goto l_error;
  }

  kemu_display_t* d = kemu_display_new(KEMU_DISPLAY_TERMINAL, 64, 32);
  if (!d) {
    fprintf(stderr, "Could not create display\n");
    goto l_error;
  }
  kemu_hmi_t* h = kemu_hmi_new(KEMU_HMI_TERMINAL);
  if (!h) {
    fprintf(stderr, "Could not create HMI\n");
    goto l_error;
  }

  if (kemu_chip8_init(&chip, d, h, args.path) != 0) {
    goto l_error;
  }
  return kemu_chip8_run(&chip);

l_error:
  return 1;
}