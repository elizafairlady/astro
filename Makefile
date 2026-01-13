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

clean:
	rm -rf $(OBJ) $(TARGET)
