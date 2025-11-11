/*
 * ==================================================================
 * FLAPPY BIRD CTF - MAIN HEADER FILE
 * ==================================================================
 * 
 * This header file contains all necessary includes, constants,
 * data structures, and function declarations for the Flappy Bird CTF.
 * 
 * When players reach level 5, the network challenge activates and
 * connects to the remote server for challenge-response protocol.
 * 
 * Author: CTF Team
 * Version: 1.0
 * ==================================================================
 */

#ifndef FLAPPY_BIRD_H
#define FLAPPY_BIRD_H

#define _POSIX_C_SOURCE 200809L

#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* Game constants */
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600
#define FPS 60
#define FRAME_TIME (1000 / FPS)

/* Bird constants */
#define BIRD_WIDTH 40
#define BIRD_HEIGHT 30
#define BIRD_X 100
#define INITIAL_BIRD_Y (WINDOW_HEIGHT / 2)
#define GRAVITY 0.8f
#define JUMP_STRENGTH -12.0f

/* Pipe constants */
#define PIPE_WIDTH 80
#define PIPE_GAP 200
#define PIPE_SPEED 3
#define PIPE_SPAWN_DISTANCE 300

/* Color structure */
typedef struct {
    Uint8 r, g, b, a;
} Color;

/* Game color palette */
#define SKY_BLUE (Color){135, 206, 235, 255}
#define GROUND_GREEN (Color){34, 139, 34, 255}
#define PIPE_GREEN (Color){0, 128, 0, 255}
#define BIRD_YELLOW (Color){255, 215, 0, 255}
#define WHITE (Color){255, 255, 255, 255}
#define BLACK (Color){0, 0, 0, 255}

/* Game structures */
typedef struct {
    float x, y;
    float velocity_y;
    bool is_alive;
} Bird;

typedef struct {
    float x;
    float top_height;
    float bottom_y;
    bool passed;
} Pipe;

typedef struct {
    SDL_Window* window;
    SDL_Renderer* renderer;
    bool running;
    Bird bird;
    Pipe pipes[3];
    int score;
    bool game_over;
    Uint32 last_pipe_spawn;
    bool network_triggered;
} Game;

/* Core game functions */
bool init_game(Game* game);
void cleanup_game(Game* game);
void handle_events(Game* game);
void update_game(Game* game);
void render_game(Game* game);
void reset_game(Game* game);

/* CTF network challenge function */
bool trigger_network_challenge(int score, float bird_x, float bird_y);

/* Utility functions */
void draw_rectangle(SDL_Renderer* renderer, float x, float y, float w, float h, Color color);
void draw_circle(SDL_Renderer* renderer, float x, float y, float radius, Color color);
bool check_collision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2);

#endif
