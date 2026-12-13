# Userspace click-wheel stand-in. Host `make test` checks the key map.

CC ?= gcc
CFLAGS ?= -Wall -Wextra -Isrc
SRCS = src/main.c src/map.c src/usb_kbd.c src/input_board.c

.PHONY: all test clean

all: dap-input

dap-input: $(SRCS)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

test: src/map.c src/map_test.c
	$(CC) $(CFLAGS) -o map_test src/map.c src/map_test.c
	./map_test

clean:
	rm -f dap-input map_test
