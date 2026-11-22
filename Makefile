CC ?= gcc
CCFLAGS :=  -Wall -Wextra -Werror -Wuninitialized -Wshadow -fsanitize=address -g -fdiagnostics-color=always -MMD -MP
LDFLAGS := -fsanitize=address

BUILD_DIR = ./build

SRCS := $(shell find ./src -iname "*.c")
INC := -I ./include
OBJS := $(patsubst %.c, $(BUILD_DIR)/%.o, $(SRCS))
DEPS := $(OBJS:.o=.d)
NAME := kemu

install: $(NAME)

# linking
$(NAME): $(OBJS)
	$(CC) $(INC) $^ -o $(BUILD_DIR)/$(NAME) $(LDFLAGS)

#building
$(BUILD_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CCFLAGS) $(INC) -c -o $@ $<

-include $(DEPS)

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)