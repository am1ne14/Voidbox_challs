CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LIBS = -lSDL2 -lm
TARGET = flappy_bird
SRCDIR = src

# Only compile the game files (exclude network files)
SOURCES = $(SRCDIR)/main.c $(SRCDIR)/game_logic.c $(SRCDIR)/graphics.c $(SRCDIR)/network.c
OBJECTS = $(SOURCES:.c=.o)

# Default target
all: $(TARGET)

# Build the executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS)

# Compile source files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@


# Clean build files
clean:
	rm -f $(SRCDIR)/*.o $(TARGET)

re: clean all
# Install SDL2 dependencies (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install libsdl2-dev

# Install SDL2 dependencies (Fedora/Red Hat)
install-deps-fedora:
	sudo dnf install SDL2-devel

# Install SDL2 dependencies (Arch Linux)
install-deps-arch:
	sudo pacman -S sdl2

# Run the game
run: $(TARGET)
	./$(TARGET)

# Debug build
debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

# Debug build
debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

# Check for memory leaks (requires valgrind)
valgrind: debug
	valgrind --leak-check=full --show-leak-kinds=all ./$(TARGET)

.PHONY: all clean install-deps install-deps-fedora install-deps-arch run debug valgrind
