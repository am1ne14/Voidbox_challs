CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -g
LIBS = -lSDL2 -lm
TARGET = flappy_bird
SRCDIR = src

# CTF build flags for maximum obfuscation and stripping
CTF_CFLAGS = -O3 -fomit-frame-pointer -ffunction-sections -fdata-sections -DNDEBUG -DCTF_BUILD -s
CTF_LDFLAGS = -Wl,--gc-sections -Wl,--strip-all -s

SOURCES = $(SRCDIR)/main.c $(SRCDIR)/game_logic.c $(SRCDIR)/graphics.c $(SRCDIR)/network.c
OBJECTS = $(SOURCES:.c=.o)

# Default build with debug symbols for development
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS)

# CTF production build - stripped and hardened for players
ctf: clean
ctf: CFLAGS = $(CTF_CFLAGS)
ctf: $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS) $(CTF_LDFLAGS)
	strip --strip-all $(TARGET) 2>/dev/null || true
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(SRCDIR)/*.o

fclean: clean
	rm -f $(TARGET)

re: fclean all

re-ctf: fclean ctf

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

run: $(TARGET)
	./$(TARGET)

debug: CFLAGS += -g3 -DDEBUG -fsanitize=address
debug: LIBS += -fsanitize=address
debug: $(TARGET)

valgrind: CFLAGS += -g3 -DDEBUG
valgrind: $(TARGET)
	valgrind --leak-check=full --show-leak-kinds=all ./$(TARGET)

# Deploy target for CTF - creates the final challenge binary
deploy-ctf: re-ctf

.PHONY: all clean fclean re re-ctf install-deps install-deps-fedora install-deps-arch run debug valgrind ctf deploy-ctf
