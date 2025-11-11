CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LIBS = -lSDL2 -lm
TARGET = flappy_bird
SRCDIR = src

CTF_CFLAGS = -O3 -fomit-frame-pointer -ffunction-sections -fdata-sections -DNDEBUG -DCTF_BUILD
CTF_LDFLAGS = -Wl,--gc-sections -Wl,--strip-all -s

SOURCES = $(SRCDIR)/main.c $(SRCDIR)/game_logic.c $(SRCDIR)/graphics.c $(SRCDIR)/network.c
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS)

ctf: CFLAGS = $(CTF_CFLAGS)
ctf: $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LIBS) $(CTF_LDFLAGS)
	@echo "CTF build complete - binary is stripped and hardened"
	@echo "Size: $(shell du -h $(TARGET) | cut -f1)"
	@echo "Symbols: $(shell nm $(TARGET) 2>/dev/null | wc -l || echo 0) remaining"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@


clean:
	rm -f $(SRCDIR)/*.o $(TARGET)

re: clean all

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

run: $(TARGET)
	./$(TARGET)

debug: CFLAGS += -g -DDEBUG
debug: $(TARGET)

valgrind: debug
	valgrind --leak-check=full --show-leak-kinds=all ./$(TARGET)

deploy-ctf: clean ctf

.PHONY: all clean re re-ctf install-deps install-deps-fedora install-deps-arch run debug valgrind ctf deploy-ctf
