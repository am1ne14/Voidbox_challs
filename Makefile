CC = gcc
CFLAGS = -Wall -Wextra -std=c99
LIBS = -lncurses
TARGET = flappy_bird
SOURCE = flappy_bird.c

# Default target
all: $(TARGET)

# Compile the game
$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(LIBS)

# Obfuscated/stripped version for CTF
ctf: $(SOURCE)
	$(CC) -O2 -s -fno-stack-protector -D_FORTIFY_SOURCE=0 -ffunction-sections -fdata-sections -o $(TARGET) $(SOURCE) $(LIBS)
	strip --strip-all --strip-unneeded $(TARGET)
	objcopy --remove-section=.comment --remove-section=.note --remove-section=.note.gnu.build-id $(TARGET)

# Clean compiled files
clean:
	rm -f $(TARGET)

# Install ncurses if needed (Ubuntu/Debian)
install-deps:
	sudo apt-get update
	sudo apt-get install libncurses5-dev libncurses-dev

# Run the game
run: $(TARGET)
	./$(TARGET)

# Monitor network activity (for testing)
monitor:
	sudo netstat -tulpn | grep $(TARGET)

# Help target
help:
	@echo "Available targets:"
	@echo "  all          - Compile the game (default)"
	@echo "  ctf          - Compile obfuscated version for CTF"
	@echo "  clean        - Remove compiled files"
	@echo "  install-deps - Install ncurses development libraries"
	@echo "  run          - Compile and run the game"
	@echo "  monitor      - Monitor network connections"
	@echo "  help         - Show this help message"

.PHONY: all ctf clean install-deps run monitor help