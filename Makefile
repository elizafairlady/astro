CC = gcc
CFLAGS = -g -Wall -Wextra -std=c11 `sdl2-config --cflags` -Isrc
LDFLAGS = `sdl2-config --libs` -lSDL2_image -lm

SRC = main.c \
      src/core/terminal.c \
      src/model/world.c \
      src/model/entity.c \
      src/controller/game.c \
      src/controller/map_gen.c \
      src/controller/ai_behaviors.c \
      src/controller/systems/fov_system.c \
      src/controller/systems/ai_system.c \
      src/controller/systems/movement_system.c \
      src/controller/systems/interaction_system.c \
      src/controller/systems/world_system.c \
      src/view/render.c

OBJ = $(SRC:.c=.o)
TARGET = astro

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $(TARGET) $(LDFLAGS)

%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Header dependencies
src/core/terminal.o: src/core/terminal.c src/core/terminal.h
src/model/world.o: src/model/world.c src/model/world.h
src/model/entity.o: src/model/entity.c src/model/entity.h src/model/components.h src/model/world.h
src/controller/game.o: src/controller/game.c src/controller/game.h src/model/game_state.h src/controller/map_gen.h
src/controller/map_gen.o: src/controller/map_gen.c src/controller/map_gen.h src/model/entity.h src/model/world.h
src/controller/systems/fov_system.o: src/controller/systems/fov_system.c src/controller/systems/fov_system.h src/model/game_state.h
src/controller/systems/ai_system.o: src/controller/systems/ai_system.c src/controller/systems/ai_system.h src/controller/game.h
src/controller/systems/movement_system.o: src/controller/systems/movement_system.c src/controller/systems/movement_system.h src/controller/game.h
src/controller/systems/interaction_system.o: src/controller/systems/interaction_system.c src/controller/systems/interaction_system.h src/controller/game.h
src/controller/systems/world_system.o: src/controller/systems/world_system.c src/controller/systems/world_system.h src/controller/game.h
src/view/render.o: src/view/render.c src/view/render.h src/model/game_state.h src/core/terminal.h
main.o: main.c src/core/terminal.h src/controller/game.h src/view/render.h

clean:
	rm -rf $(OBJ) $(TARGET)
