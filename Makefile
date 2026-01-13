CC = gcc
CFLAGS = -g -Wall -Wextra -std=c11 `sdl2-config --cflags` -Isrc
LDFLAGS = `sdl2-config --libs` -lSDL2_image -lm
SRC = main.c src/core/terminal.c src/game/game.c src/game/map_gen.c
OBJ = $(SRC:.c=.o)
TARGET = roguelike

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Header dependencies
src/core/terminal.o: src/core/terminal.c src/core/terminal.h
src/game/game.o: src/game/game.c src/game/game.h src/game/entity.h src/game/world.h src/game/map_gen.h src/core/terminal.h
src/game/map_gen.o: src/game/map_gen.c src/game/map_gen.h src/game/entity.h src/game/world.h
main.o: main.c src/core/terminal.h src/game/game.h

clean:
	rm -rf $(OBJ) $(TARGET)
