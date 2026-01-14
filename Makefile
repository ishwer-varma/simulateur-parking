PKG_CONFIG ?= pkg-config

HAS_RAYLIB := $(shell $(PKG_CONFIG) --exists raylib && echo yes)

CC = gcc
CFLAGS = -Wall -std=c99 -Iinclude
LDFLAGS += -lm

ifeq ($(HAS_RAYLIB),yes)
    CFLAGS += $(shell $(PKG_CONFIG) --cflags raylib)
    LDFLAGS += $(shell $(PKG_CONFIG) --libs raylib)
else
    RAYLIB_PATH ?= /usr/local
    CFLAGS += -I$(RAYLIB_PATH)/include
    LDFLAGS += -L$(RAYLIB_PATH)/lib -lraylib -lGL -lpthread -ldl -lrt -lX11
endif

SRC = src/main.c src/simulation.c src/render.c src/audio_manager.c
OBJ = $(SRC:.c=.o)
TARGET = parking_sim

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) -o $@ $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f src/*.o $(TARGET)

