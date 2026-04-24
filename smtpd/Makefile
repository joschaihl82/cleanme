# Tiny Makefile for smtp_server.c
# Josh: constants grouped, explicit flags, reproducible build.

CC      := cc
CFLAGS  := -Wall -Wextra -O2 -pthread
LDFLAGS := -lssl -lcrypto -lresolv
SRC     := serv.c
BIN     := serv

.PHONY: all clean

all: $(BIN)

$(BIN): $(SRC)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(BIN)

