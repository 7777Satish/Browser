CC = gcc
CPPFLAGS += -Iinclude
CFLAGS ?= -g
CFLAGS += -std=gnu11 -Wall -pthread
LDLIBS += -lSDL2 -lSDL2_gfx -lSDL2_image -lSDL2_ttf -lm -lcurl -pthread

SRC_DIR := src
OBJ_DIR ?= build
TARGET ?= main

SRCS := $(sort $(shell find $(SRC_DIR) -name '*.c'))
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

all: $(TARGET)

$(TARGET): $(OBJS) Makefile
	$(CC) $(LDFLAGS) $(OBJS) $(LDLIBS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c Makefile
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

run: all
	./$(TARGET)

clean:
	rm -rf $(OBJ_DIR) $(TARGET)

-include $(DEPS)

.PHONY: all run clean
