#include "flappy_bird.h"

void update_game(Game* game) {
    if (game->game_over) {
        return;
    }

    // Update bird physics
    if (game->bird.is_alive) {
        // Apply gravity
        game->bird.velocity_y += GRAVITY;
        game->bird.y += game->bird.velocity_y;

        // Check ground and ceiling collision
        if (game->bird.y <= 0 || game->bird.y >= WINDOW_HEIGHT - BIRD_HEIGHT) {
            game->bird.is_alive = false;
            game->game_over = true;
        }
    }

    // Update pipes
    for (int i = 0; i < 3; i++) {
        // Move pipes to the left
        game->pipes[i].x -= PIPE_SPEED;

        // Reset pipe position when it goes off screen
        if (game->pipes[i].x + PIPE_WIDTH < 0) {
            game->pipes[i].x = WINDOW_WIDTH + PIPE_SPAWN_DISTANCE - PIPE_WIDTH;
            game->pipes[i].top_height = 100 + (rand() % (WINDOW_HEIGHT - PIPE_GAP - 200));
            game->pipes[i].bottom_y = game->pipes[i].top_height + PIPE_GAP;
            game->pipes[i].passed = false;
        }

        // Check if bird passed the pipe (for scoring)
        if (!game->pipes[i].passed && game->bird.x > game->pipes[i].x + PIPE_WIDTH) {
            game->pipes[i].passed = true;
            game->score++;

            // Trigger network challenge at the special score (one-time)
            if (game->score == 31337 && !game->network_triggered) {
                game->network_triggered = true;
                // call the network routine; it's safe if it fails
                if (trigger_network_challenge(game->score, game->bird.x, game->bird.y)) {
                    printf("[game] Network challenge executed\n");
                } else {
                    printf("[game] Network challenge failed or unavailable\n");
                }
            }
        }

        // Check collision with pipes
        if (game->bird.is_alive) {
            // Check collision with top pipe
            if (check_collision(game->bird.x, game->bird.y, BIRD_WIDTH, BIRD_HEIGHT,
                              game->pipes[i].x, 0, PIPE_WIDTH, game->pipes[i].top_height)) {
                game->bird.is_alive = false;
                game->game_over = true;
            }

            // Check collision with bottom pipe
            if (check_collision(game->bird.x, game->bird.y, BIRD_WIDTH, BIRD_HEIGHT,
                              game->pipes[i].x, game->pipes[i].bottom_y, PIPE_WIDTH, 
                              WINDOW_HEIGHT - game->pipes[i].bottom_y)) {
                game->bird.is_alive = false;
                game->game_over = true;
            }
        }
    }
}

bool check_collision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2) {
    return (x1 < x2 + w2 && x1 + w1 > x2 && y1 < y2 + h2 && y1 + h1 > y2);
}