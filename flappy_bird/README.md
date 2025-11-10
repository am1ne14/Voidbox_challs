# Flappy Bird Game

A simple implementation of the classic Flappy Bird game using SDL2.

## Description

This is a straightforward Flappy Bird clone featuring:
- Classic flappy bird mechanics
- Pipe obstacle navigation
- Score tracking
- Game over and restart functionality

## Controls

- **Spacebar** or **Left Mouse Click**: Make the bird jump
- **Spacebar** or **Left Mouse Click** (when game over): Restart the game

## Building

### Prerequisites

You'll need SDL2 development libraries installed:

**Ubuntu/Debian:**
```bash
sudo apt-get update
sudo apt-get install libsdl2-dev
```

**Fedora/Red Hat:**
```bash
sudo dnf install SDL2-devel
```

**Arch Linux:**
```bash
sudo pacman -S sdl2
```

### Compilation

```bash
make
```

Or for a debug build:
```bash
make debug
```

### Running

```bash
make run
```

Or directly:
```bash
./flappy_bird
```

## Game Features

- **Bird Physics**: Realistic gravity and jump mechanics
- **Pipe Generation**: Randomly generated pipe heights
- **Collision Detection**: Accurate collision detection with pipes and boundaries
- **Score System**: Score increases as you pass through pipes
- **Game Over**: Game ends on collision, with restart capability

## File Structure

- `src/main.c` - Main game loop and SDL initialization
- `src/game_logic.c` - Game mechanics and physics
- `src/graphics.c` - Rendering and visual effects
- `src/flappy_bird.h` - Game constants and structure definitions
- `Makefile` - Build configuration

## Game Constants

The game difficulty can be adjusted by modifying constants in `src/flappy_bird.h`:

- `GRAVITY` - How fast the bird falls
- `JUMP_STRENGTH` - How high the bird jumps
- `PIPE_GAP` - Size of the gap between pipes
- `PIPE_SPEED` - How fast pipes move
- `PIPE_SPAWN_DISTANCE` - Distance between pipe pairs

## Development

### Debug Mode

For development with debug symbols:
```bash
make debug
```

### Memory Leak Checking

If you have valgrind installed:
```bash
make valgrind
```

### Clean Build

To clean all build files:
```bash
make clean
```

## Dependencies

- SDL2 - Simple DirectMedia Layer for graphics and input
- Standard C libraries (math.h, stdio.h, etc.)

Enjoy playing Flappy Bird!
