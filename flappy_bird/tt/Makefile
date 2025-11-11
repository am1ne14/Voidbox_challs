CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LIBS = -lSDL2 -lm
TARGET = flappy_bird
SRCDIR = src

# CTF hardened build flags
CTF_CFLAGS = -O3 -fomit-frame-pointer -ffunction-sections -fdata-sections -DNDEBUG -DCTF_BUILD
CTF_LDFLAGS = -Wl,--gc-sections -Wl,--strip-all -s

# Only compile the game files (exclude network files)
SOURCES = $(SRCDIR)/main.c $(SRCDIR)/game_logic.c $(SRCDIR)/graphics.c $(SRCDIR)/network.c
OBJECTS = $(SOURCES:.c=.o)

# Default target (development build)
all: $(TARGET)

# Development build
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS)

# CTF hardened build - strips symbols and removes debug output
ctf: CFLAGS = $(CTF_CFLAGS)
ctf: $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS) $(CTF_LDFLAGS)
	@echo "CTF build complete - binary is stripped and hardened"
	@echo "Size: $(shell du -h $(TARGET) | cut -f1)"
	@echo "Symbols: $(shell nm $(TARGET) 2>/dev/null | wc -l || echo 0) remaining"

# Compile source files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@


# Clean build files
clean:
	rm -f $(SRCDIR)/*.o $(TARGET)

# Rebuild everything
re: clean all

# Rebuild CTF version  
re-ctf: clean ctf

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

# Debug build (development only - not for CTF)
debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

# Check for memory leaks (requires valgrind)
valgrind: debug
	valgrind --leak-check=full --show-leak-kinds=all ./$(TARGET)

# CTF deployment target - creates final challenge binary
deploy-ctf: clean ctf
	@echo "================================================="
	@echo "CTF DEPLOYMENT BUILD COMPLETE"
	@echo "================================================="
	@echo "Binary: $(TARGET)"
	@echo "Size: $(shell du -h $(TARGET) | cut -f1)"
	@echo "Hardening: Symbols stripped, debug output disabled"
	@echo "Ready for CTF deployment!"
	@echo "================================================="

.PHONY: all clean re re-ctf install-deps install-deps-fedora install-deps-arch run debug valgrind ctf deploy-ctf
