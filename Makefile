# Chemin par défaut de Raylib (L'utilisateur peut avoir besoin de changer ceci s'il n'est pas installé globalement)
# Sur Linux, nous préférons pkg-config
PKG_CONFIG ?= pkg-config

# Vérifier si raylib est disponible via pkg-config
HAS_RAYLIB := $(shell $(PKG_CONFIG) --exists raylib && echo yes)

CC = gcc
CFLAGS = -Wall -std=c99 -Iinclude
LDFLAGS += -lm
# LDFLAGS = -Llib # Ne pas inclure la lib locale par défaut car elle contient des binaires Windows

ifeq ($(HAS_RAYLIB),yes)
    CFLAGS += $(shell $(PKG_CONFIG) --cflags raylib)
    LDFLAGS += $(shell $(PKG_CONFIG) --libs raylib)
else
    # Repli vers le chemin par défaut ou fourni par l'utilisateur si pkg-config échoue
    # En supposant que l'installation standard soit dans /usr/local ou similaire si non trouvé par pkg-config
    # Ou l'utilisateur peut définir RAYLIB_PATH
    RAYLIB_PATH ?= /usr/local
    CFLAGS += -I$(RAYLIB_PATH)/include
    LDFLAGS += -L$(RAYLIB_PATH)/lib -lraylib -lGL -lpthread -ldl -lrt -lX11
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

