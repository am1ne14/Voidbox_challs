#include "flappy_bird.h"

#define MIN_PIPE_HEIGHT 100
#define PIPE_HEIGHT_RANGE (WINDOW_HEIGHT - PIPE_GAP - 200)

#define COLLISION_MARGIN 0

void update_game(Game* game)
{
    if (game->game_over) {
        return;
    }
    if (game->bird.is_alive)
    {
        game->bird.velocity_y += GRAVITY;
        game->bird.y += game->bird.velocity_y;
        if (game->bird.y <= 0 || game->bird.y >= WINDOW_HEIGHT - BIRD_HEIGHT) {
            game->bird.is_alive = false;
            game->game_over = true;
            //printf("[GAME] Bird hit boundary! Game Over.\n");
        }
    }
    for (int pipe_index = 0; pipe_index < 3; pipe_index++)
    {
        game->pipes[pipe_index].x -= PIPE_SPEED;
        if (game->pipes[pipe_index].x + PIPE_WIDTH < 0) {
            game->pipes[pipe_index].x = WINDOW_WIDTH + PIPE_SPAWN_DISTANCE - PIPE_WIDTH;
            game->pipes[pipe_index].top_height = MIN_PIPE_HEIGHT + 
                (rand() % PIPE_HEIGHT_RANGE);
            game->pipes[pipe_index].bottom_y = game->pipes[pipe_index].top_height + PIPE_GAP;
            game->pipes[pipe_index].passed = false;
            //printf("[GAME] Pipe %d recycled at x=%.1f, top_height=%.1f\n", 
                   //pipe_index, game->pipes[pipe_index].x, game->pipes[pipe_index].top_height);
        }
        if (!game->pipes[pipe_index].passed && 
            game->bird.x > game->pipes[pipe_index].x + PIPE_WIDTH) {
            game->pipes[pipe_index].passed = true;
            game->score++;
            //printf("[GAME] Score increased! Current score: %d\n", game->score);
            if (game->score == 3 && !game->network_triggered)//AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA
            {
                game->network_triggered = true;
                bool challenge_result = trigger_network_challenge(
                    game->score, 
                    game->bird.x, 
                    game->bird.y
                );
            }
        }
        if (game->bird.is_alive) {
            bool top_pipe_collision = check_collision(
                game->bird.x, game->bird.y, BIRD_WIDTH, BIRD_HEIGHT,
                game->pipes[pipe_index].x, 0, PIPE_WIDTH, game->pipes[pipe_index].top_height
            );
            bool bottom_pipe_collision = check_collision(
                game->bird.x, game->bird.y, BIRD_WIDTH, BIRD_HEIGHT,
                game->pipes[pipe_index].x, game->pipes[pipe_index].bottom_y,
                PIPE_WIDTH, WINDOW_HEIGHT - game->pipes[pipe_index].bottom_y
            );
            if (top_pipe_collision || bottom_pipe_collision) {
                game->bird.is_alive = false;
                game->game_over = true;
                //printf("[GAME] Bird collided with pipe %d! Game Over.\n", pipe_index);
                //printf("[GAME] Final score: %d\n", game->score);
            }
        }
    }
}
bool check_collision(float x1, float y1, float w1, float h1, float x2, float y2, float w2, float h2)
{
    x1 += COLLISION_MARGIN;
    y1 += COLLISION_MARGIN;
    w1 -= 2 * COLLISION_MARGIN;
    h1 -= 2 * COLLISION_MARGIN;
    bool x_overlap = (x1 < x2 + w2) && (x1 + w1 > x2);
    bool y_overlap = (y1 < y2 + h2) && (y1 + h1 > y2);
    return x_overlap && y_overlap;
}