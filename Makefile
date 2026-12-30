ifeq ($(PLATFORM),linux)
CC := gcc
PLATFORM_DIR := ./src/platform/linux
BUILD_DIR := ./build/linux
CCFLAGS := -fsanitize=address
LDFLAGS := -fsanitize=address
else ifeq ($(PLATFORM),win)
CC := i686-w64-mingw32-gcc
PLATFORM_DIR := ./src/platform/windows
BUILD_DIR := ./build/win
EXE=.exe
endif

CCFLAGS +=  -Wall -Wextra -Werror -Wuninitialized -Wshadow  -g -fdiagnostics-color=always -MMD -MP

SRCS := $(shell find ./src $(PLATFORM_DIR) -maxdepth 1 -iname "*.c")
INC := -I ./include
OBJS := $(patsubst %.c, $(BUILD_DIR)/%.o, $(SRCS))
DEPS := $(OBJS:.o=.d)
NAME := kemu

install: $(NAME)

# linking
$(NAME): $(OBJS)
	$(CC) $(INC) $^ -o $(BUILD_DIR)/$(NAME)$(EXE) $(LDFLAGS)

#building
$(BUILD_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CCFLAGS) $(INC) -c -o $@ $<

-include $(DEPS)

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)