# Compilateur
CC = gcc

# Options de compilation
CFLAGS = -Wall -Wextra -std=c99

# Nom de l'exécutable
TARGET = simulateur_parking

CC = gcc
CFLAGS = -Wall -Wextra -std=c99

all:
	$(CC) $(CFLAGS) -o simulateur_parking main.c game.c car.c -lm
	@echo "Done!"

clean:
	rm -f simulateur_parking

run: all
	./simulateur_parking

.PHONY: all clean run