CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -pedantic -O2
CPPFLAGS = -Iinclude -Ivendor/tomlc99 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -D_GNU_SOURCE
LDFLAGS ?=
LDLIBS = -lpthread -lm

ifeq ($(ASAN),1)
    CFLAGS += -fsanitize=address,undefined -g
    LDFLAGS += -fsanitize=address,undefined
endif

ifeq ($(DEBUG),1)
    CFLAGS += -g -O0
endif

SRCS = src/main.c \
       src/terminal.c \
       src/clock_digits.c \
       src/theme.c \
       src/sun.c \
       src/scene.c \
       src/visitors.c \
       src/stage.c \
       src/holidays.c \
       src/daily.c \
       src/memes.c \
       src/config.c \
       src/sanitize.c \
       src/widgets.c \
       src/app.c \
       vendor/tomlc99/toml.c

OBJS = $(patsubst src/%.c,obj/%.o,$(filter src/%,$(SRCS))) obj/vendor_toml.o
TARGET = bin/eclock

TEST_SRCS = tests/test_runner.c \
            tests/test_clock_digits.c \
            tests/test_sanitize.c \
            tests/test_config.c \
            tests/test_layout.c

TEST_OBJS = $(patsubst tests/%.c,obj/tests/%.o,$(TEST_SRCS))
TEST_TARGET = bin/test_runner

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJS) | bin
	$(CC) $(LDFLAGS) -o $@ $(OBJS) $(LDLIBS)

obj/%.o: src/%.c | obj
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

obj/vendor_toml.o: vendor/tomlc99/toml.c | obj
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

bin obj obj/tests:
	mkdir -p $@

test: $(TEST_TARGET)
	@./$(TEST_TARGET)

$(TEST_TARGET): $(filter-out obj/main.o,$(OBJS)) $(TEST_OBJS) | bin
	$(CC) $(LDFLAGS) -o $@ $^ $(LDLIBS)

obj/tests/%.o: tests/%.c | obj/tests
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

clean:
	rm -rf obj bin
