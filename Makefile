CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -Iinclude
LDFLAGS ?=

BUILD_DIR := build

APP_SRCS := src/main.c src/greeter.c
TEST_SRCS := tests/test_greeter.c src/greeter.c

APP_BIN := $(BUILD_DIR)/app
TEST_BIN := $(BUILD_DIR)/test_greeter

.PHONY: all test clean

all: $(APP_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(APP_BIN): $(APP_SRCS) include/greeter.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(APP_SRCS) -o $@ $(LDFLAGS)

$(TEST_BIN): $(TEST_SRCS) include/greeter.h tests/test_framework.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(TEST_SRCS) -o $@ $(LDFLAGS)

test: $(TEST_BIN)
	./$(TEST_BIN)

clean:
	rm -rf $(BUILD_DIR)
