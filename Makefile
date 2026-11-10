# Compiler
CC = gcc

# Compiler flags
CFLAGS = -Wall -Wextra -std=c11 -Icommon

# Debug control
DEBUG ?= 0

ifeq ($(DEBUG),1)
CFLAGS += -DENABLE_DEBUG
endif

# Shared library
LIB = common/libcommon.so

# Runtime library path
RPATH = -Wl,-rpath,'$$ORIGIN/../common'

.PHONY: all clean test-build

# Build main programs
all: $(LIB) server/server client/client

# Build shared library
$(LIB): common/net_utils.c common/net_utils.h
	$(CC) $(CFLAGS) -fPIC -shared common/net_utils.c -o $(LIB)

# Build Server
server/server: server/server.c common/game.c common/game.h common/net_utils.h $(LIB)
	$(CC) $(CFLAGS) server/server.c common/game.c -Lcommon -lcommon $(RPATH) -o server/server

# Build Client
client/client: client/client.c common/net_utils.h $(LIB)
	$(CC) $(CFLAGS) client/client.c -Lcommon -lcommon $(RPATH) -o client/client

# Build all test programs
test-build: tests/hold_client tests/test_game tests/test_r03_disconnect tests/server_r02_before

# Concurrent Client Test
tests/hold_client: tests/hold_client.c common/net_utils.h $(LIB)
	$(CC) $(CFLAGS) tests/hold_client.c -Lcommon -lcommon $(RPATH) -o tests/hold_client

# Game Logic Test
tests/test_game: tests/test_game.c common/game.c common/game.h
	$(CC) $(CFLAGS) tests/test_game.c common/game.c -o tests/test_game

# R03 Abnormal Disconnection Test
tests/test_r03_disconnect: tests/test_r03_disconnect.c common/net_utils.h $(LIB)
	$(CC) $(CFLAGS) tests/test_r03_disconnect.c -Lcommon -lcommon $(RPATH) -o tests/test_r03_disconnect

# R02 Before Robustness Test
tests/server_r02_before: tests/server_r02_before.c tests/recv_line_before.c common/game.c common/game.h common/net_utils.h $(LIB)
	$(CC) $(CFLAGS) tests/server_r02_before.c tests/recv_line_before.c common/game.c -Lcommon -lcommon $(RPATH) -o tests/server_r02_before

# Clean generated files
clean:
	rm -f server/server client/client $(LIB)
	rm -f tests/hold_client tests/test_game
	rm -f tests/test_r03_disconnect tests/server_r02_before
