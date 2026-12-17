# Makefile

CC				:= gcc

BUILD_DIR		:= ./out
TARGET			:= $(BUILD_DIR)/goethe
TARGET_TOOLS	:= $(BUILD_DIR)/gen_dry

SRCS			:= log.c export.c data.c rand.c adam.c \
				   bptt.c units.c model.c train.c goethe.c
TOOLS_SRCS		:= log.c data.c rand.c gen_dry.c

OBJS			= $(SRCS:%.c=$(BUILD_DIR)/%.o)
TOOLS_OBJS		= $(TOOLS_SRCS:%.c=$(BUILD_DIR)/%.o)

CFLAGS			:= -std=c99 -Wall -Wextra -O3 \
				   -march=native -pthread -I./inc/
LDFLAGS			:= -lm -pthread

.PHONY: all
all: $(TARGET) $(TARGET_TOOLS)

.PHONY: tools
tools: $(TARGET_TOOLS)

inc/config.h:
	@cp inc/config.def.h $@

$(OBJS) $(TOOLS_OBJS): $(wildcard inc/*.h) inc/config.h

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

$(TARGET_TOOLS): $(TOOLS_OBJS)
	$(CC) $(CFLAGS) $^ $(LDFLAGS) -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ -c $<

.PHONY: clean
clean:
	rm -rf $(BUILD_DIR)
