# Makefile

CC			:= gcc

BUILD_DIR	:= ./out
TARGET		:= $(BUILD_DIR)/goethe

SRCS		:= export.c units.c model.c train.c data.c rand.c goethe.c
OBJS		= $(SRCS:%.c=$(BUILD_DIR)/%.o)

CFLAGS		:= -std=c99 -Wall -Wextra -O3 -march=native -pthread -I./inc/ #-g -fsanitize=address,undefined 
LDFLAGS		:= -lm -pthread #-lasan -g

.PHONY: all
all: $(TARGET)

$(OBJS): $(wildcard inc/*.h)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

$(BUILD_DIR)/%.o: %.c
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ -c $<

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)
