CC ?= cc
CPPFLAGS += -Iinclude
CFLAGS ?= -std=gnu11 -Wall -Wextra -Werror -g
BUILD_DIR := build
SOURCES := src/list/list.c src/list/slist.c src/list/dlist.c src/list/intrusive_list.c src/list/cdlist.c
TESTS := $(BUILD_DIR)/test_list $(BUILD_DIR)/test_ownership $(BUILD_DIR)/test_create $(BUILD_DIR)/test_types $(BUILD_DIR)/test_generic $(BUILD_DIR)/test_intrusive_list
HEADERS := $(wildcard include/containers/*.h src/list/*.h)

.PHONY: test clean

test: $(TESTS)
	@set -e; for test in $(abspath $(TESTS)); do "$$test"; done

$(BUILD_DIR)/%: test/list/%.c $(SOURCES) $(HEADERS) | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(SOURCES) $(LDFLAGS) $(LDLIBS) -o $@

$(BUILD_DIR):
	mkdir -p $@

clean:
	rm -rf $(BUILD_DIR)
