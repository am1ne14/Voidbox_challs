#include "flappy_bird.h"

bool init_game(Game* game) {
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    // Create window
    game->window = SDL_CreateWindow("Flappy Bird",
                                   SDL_WINDOWPOS_UNDEFINED,
                                   SDL_WINDOWPOS_UNDEFINED,
                                   WINDOW_WIDTH,
                                   WINDOW_HEIGHT,
                                   SDL_WINDOW_SHOWN);
    
    if (game->window == NULL) {
        printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    // Create renderer
    game->renderer = SDL_CreateRenderer(game->window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (game->renderer == NULL) {
        printf("Renderer could not be created! SDL_Error: %s\n", SDL_GetError());
        return false;
    }

    // Initialize game state
    game->running = true;
    game->game_over = false;
    game->score = 0;
    game->last_pipe_spawn = 0;
    game->network_triggered = false;
    memset(game->server_response, 0, sizeof(game->server_response));

    // Initialize bird
    game->bird.x = BIRD_X;
    game->bird.y = INITIAL_BIRD_Y;
    game->bird.velocity_y = 0;
    game->bird.is_alive = true;

    // Initialize pipes
    for (int i = 0; i < 3; i++) {
        game->pipes[i].x = WINDOW_WIDTH + i * PIPE_SPAWN_DISTANCE;
        game->pipes[i].top_height = 100 + (rand() % (WINDOW_HEIGHT - PIPE_GAP - 200));
        game->pipes[i].bottom_y = game->pipes[i].top_height + PIPE_GAP;
        game->pipes[i].passed = false;
    }

    return true;
}

void cleanup_game(Game* game) {
    if (game->renderer) {
        SDL_DestroyRenderer(game->renderer);
        game->renderer = NULL;
    }
    
    if (game->window) {
        SDL_DestroyWindow(game->window);
        game->window = NULL;
    }
    
    SDL_Quit();
}

void handle_events(Game* game) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
            case SDL_QUIT:
                game->running = false;
                break;
            case SDL_KEYDOWN:
                if (e.key.keysym.sym == SDLK_SPACE) {
                    if (game->game_over) {
                        reset_game(game);
                    } else if (game->bird.is_alive) {
                        game->bird.velocity_y = JUMP_STRENGTH;
                    }
                }
                break;
            case SDL_MOUSEBUTTONDOWN:
                if (e.button.button == SDL_BUTTON_LEFT) {
                    if (game->game_over) {
                        reset_game(game);
                    } else if (game->bird.is_alive) {
                        game->bird.velocity_y = JUMP_STRENGTH;
                    }
                }
                break;
        }
    }
}

void reset_game(Game* game) {
    game->game_over = false;
    game->score = 0;
    
    // Reset bird
    game->bird.x = BIRD_X;
    game->bird.y = INITIAL_BIRD_Y;
    game->bird.velocity_y = 0;
    game->bird.is_alive = true;
    
    // Reset pipes
    for (int i = 0; i < 3; i++) {
        game->pipes[i].x = WINDOW_WIDTH + i * PIPE_SPAWN_DISTANCE;
        game->pipes[i].top_height = 100 + (rand() % (WINDOW_HEIGHT - PIPE_GAP - 200));
        game->pipes[i].bottom_y = game->pipes[i].top_height + PIPE_GAP;
        game->pipes[i].passed = false;
    }
}

void trigger_network_challenge(Game* game) {
    if (game->network_triggered) return;
    
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return;
    
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(1337);  // Your VPS port
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);  // Replace with your VPS IP
    
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) == 0) {
        // Read question from server
        char buffer[256] = {0};
        recv(sock, buffer, sizeof(buffer)-1, 0);
        
        // Send "yes" 4 times as requested
        for (int i = 0; i < 4; i++) {
            send(sock, "yes\n", 4, 0);
            SDL_Delay(100); // Small delay between sends
        }
        
        // Read flag response
        memset(buffer, 0, sizeof(buffer));
        recv(sock, buffer, sizeof(buffer)-1, 0);
        
        strcpy(game->server_response, buffer);
        printf("FLAG: %s\n", buffer);
        
        game->network_triggered = true;
    }
    
    close(sock);
}

int main(int argc __attribute__((unused)), char* args[] __attribute__((unused))) {
    Game game = {0};
    
    if (!init_game(&game)) {
        cleanup_game(&game);
        return 1;
    }

    Uint32 frame_start;
    int frame_time;

    while (game.running) {
        frame_start = SDL_GetTicks();

        handle_events(&game);
        update_game(&game);
        
        // Check for score 1337 trigger for CTF challenge
        if (game.score == 1337 && !game.network_triggered) {
            trigger_network_challenge(&game);
        }
        
        render_game(&game);

        frame_time = SDL_GetTicks() - frame_start;
        if (frame_time < FRAME_TIME) {
            SDL_Delay(FRAME_TIME - frame_time);
        }
    }

    cleanup_game(&game);
    return 0;
}