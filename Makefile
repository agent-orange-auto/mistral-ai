CC      ?= gcc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -Iinclude
LDFLAGS ?=
LDLIBS  ?= -pthread

BUILD_DIR := build

APP_SRCS := src/main.c src/config.c src/server.c src/greeter.c
greeter_SRCS := src/greeter.c
config_SRCS := src/config.c

APP_BIN := $(BUILD_DIR)/app
TEST_BINS := $(BUILD_DIR)/test_greeter $(BUILD_DIR)/test_config

.PHONY: all test clean

all: $(APP_BIN)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(APP_BIN): $(APP_SRCS) $(wildcard include/*.h) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) $(APP_SRCS) -o $@ $(LDFLAGS) $(LDLIBS)

$(BUILD_DIR)/test_%: tests/test_%.c $(wildcard include/*.h) tests/test_framework.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CPPFLAGS) $< $($*_SRCS) -o $@ $(LDFLAGS) $(LDLIBS)

test: $(TEST_BINS)
	@for bin in $(TEST_BINS); do ./$$bin || exit 1; done

clean:
	rm -rf $(BUILD_DIR)
