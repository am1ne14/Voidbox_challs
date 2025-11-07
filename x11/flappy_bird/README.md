# Flappy Bird Clone

A smooth and responsive Flappy Bird clone built with SDL2 and C, featuring good graphics and optimized performance.

## Features

- **Smooth gameplay** running at 60 FPS with V-Sync
- **Beautiful graphics** with gradient backgrounds, detailed bird sprite, and pipe rendering
- **Responsive controls** - Space bar or mouse click to jump
- **Collision detection** with precise hit-boxes
- **Score tracking** with custom digit rendering
- **Game over screen** with restart functionality
- **Optimized performance** for smooth gameplay

## Requirements

- GCC compiler
- SDL2 development libraries
- Linux/Unix system (tested on Ubuntu)

## Installation

### Install SDL2 Dependencies

**Ubuntu/Debian:**
```bash
make install-deps
```

**Fedora/Red Hat:**
```bash
make install-deps-fedora
```

**Arch Linux:**
```bash
make install-deps-arch
```

**Manual installation:**
```bash
# Ubuntu/Debian
sudo apt-get install libsdl2-dev

# Fedora
sudo dnf install SDL2-devel

# Arch Linux
sudo pacman -S sdl2
```

## Building and Running

### Quick Start
```bash
# Build and run the game
make && make run
```

### Build Options
```bash
# Build the game
make

# Run the game
make run

# Debug build
make debug

# Clean build files
make clean

# Check for memory leaks (requires valgrind)
make valgrind
```

## How to Play

- **Jump**: Press `Space` or click the left mouse button
- **Restart**: When game over, press `Space` or click to restart
- **Quit**: Close the window or press `Ctrl+C` in terminal

### Objective
- Guide the bird through the pipes without hitting them
- Each pipe you pass through increases your score
- Try to get the highest score possible!

## Game Mechanics

- **Gravity**: The bird constantly falls due to gravity
- **Jump**: Each jump gives the bird upward momentum
- **Pipes**: Move from right to left at constant speed
- **Collision**: Game ends when bird hits pipes, ground, or ceiling
- **Scoring**: One point for each pipe successfully passed

## Technical Details

### Performance Optimizations
- V-Sync enabled for smooth 60 FPS gameplay
- Efficient collision detection using AABB (Axis-Aligned Bounding Box)
- Optimized rendering with hardware acceleration
- Frame time limiting to maintain consistent performance

### Graphics Features
- Custom bird sprite with eye and beak details
- Gradient sky background
- Textured ground with pattern
- 3D-effect pipes with caps and outlines
- Custom font rendering for score display

### Architecture
- Modular design with separate files for:
  - `main.c` - Game initialization and main loop
  - `game_logic.c` - Game physics and collision detection
  - `graphics.c` - All rendering functions
  - `flappy_bird.h` - Constants, structures, and function declarations

## Troubleshooting

### Common Issues

**SDL2 not found:**
```bash
# Make sure SDL2 is installed
sudo apt-get install libsdl2-dev

# Check if pkg-config can find SDL2
pkg-config --cflags --libs sdl2
```

**Permission denied:**
```bash
# Make sure the binary is executable
chmod +x flappy_bird
```

**Poor performance:**
- Ensure your graphics drivers are up to date
- The game uses V-Sync, so performance is tied to your display refresh rate
- For older hardware, you can disable V-Sync by removing `SDL_RENDERER_PRESENTVSYNC` flag

## Customization

You can easily modify the game by editing constants in `src/flappy_bird.h`:

- `GRAVITY` - How fast the bird falls
- `JUMP_STRENGTH` - How high the bird jumps
- `PIPE_SPEED` - How fast pipes move
- `PIPE_GAP` - Space between pipes
- Window dimensions, colors, and more

## Development

### Project Structure
```
flappy_bird/
├── src/
│   ├── flappy_bird.h    # Headers and constants
│   ├── main.c           # Main game loop
│   ├── game_logic.c     # Physics and collision
│   └── graphics.c       # Rendering functions
├── Makefile             # Build configuration
└── README.md           # This file
```

### Contributing
Feel free to submit issues and pull requests. Some ideas for improvements:
- Sound effects and music
- Particle effects
- Better graphics/sprites
- High score persistence
- Multiple difficulty levels

## License

This project is open source and available under the MIT License.