CC ?= gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
LDLIBS_COMMON = -pthread
CORE = board.c rules.c pcg_basic.c monte_carlo.c

.PHONY: all console gui clean
all: hex

hex: main.c ui_raylib.c $(CORE)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS_COMMON) -lm $$(pkg-config --cflags --libs raylib)

gui: hex

clean:
	rm -f hex *.o
