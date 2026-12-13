# Userspace holder for the BQ25601D input current limit.

CC ?= gcc
CFLAGS ?= -Wall -Wextra -Isrc

.PHONY: all clean

all: bq25601

bq25601: src/bq25601.c src/bq25601.h
	$(CC) $(CFLAGS) -o $@ src/bq25601.c

clean:
	rm -f bq25601
