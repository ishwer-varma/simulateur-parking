# Default Raylib path (User might need to change this if not installed globally)
# On Linux, we prefer pkg-config
PKG_CONFIG ?= pkg-config

# Check if raylib is available via pkg-config
HAS_RAYLIB := $(shell $(PKG_CONFIG) --exists raylib && echo yes)

CC = gcc
CFLAGS = -Wall -std=c99 -Iinclude
# LDFLAGS = -Llib # Do not include local lib by default as it contains Windows binaries

ifeq ($(HAS_RAYLIB),yes)
    CFLAGS += $(shell $(PKG_CONFIG) --cflags raylib)
    LDFLAGS += $(shell $(PKG_CONFIG) --libs raylib)
else
    # Fallback to default or user-provided path if pkg-config fails
    # Assuming standard install might be in /usr/local or similar if not in pkg-config
    # Or user can set RAYLIB_PATH
    RAYLIB_PATH ?= /usr/local
    CFLAGS += -I$(RAYLIB_PATH)/include
    LDFLAGS += -L$(RAYLIB_PATH)/lib -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
endif

SRC = src/main.c src/simulation.c src/render.c
OBJ = $(SRC:.c=.o)
TARGET = parking_sim

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f src/*.o $(TARGET)

