#include "flappy_bird.h"

void draw_rectangle(SDL_Renderer* renderer, float x, float y, float w, float h, Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_Rect rect = {(int)x, (int)y, (int)w, (int)h};
    SDL_RenderFillRect(renderer, &rect);
}

void draw_circle(SDL_Renderer* renderer, float x, float y, float radius, Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    
    for (int dy = -radius; dy <= radius; dy++) {
        for (int dx = -radius; dx <= radius; dx++) {
            if (dx*dx + dy*dy <= radius*radius) {
                SDL_RenderDrawPoint(renderer, (int)(x + dx), (int)(y + dy));
            }
        }
    }
}

void render_bird(SDL_Renderer* renderer, Bird* bird) {
    // Bird body (yellow circle)
    draw_circle(renderer, bird->x + BIRD_WIDTH/2, bird->y + BIRD_HEIGHT/2, BIRD_WIDTH/2 - 2, BIRD_YELLOW);
    
    // Bird outline
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    for (int angle = 0; angle < 360; angle += 10) {
        float rad = angle * M_PI / 180.0f;
        int outline_x = (int)(bird->x + BIRD_WIDTH/2 + cos(rad) * (BIRD_WIDTH/2 - 1));
        int outline_y = (int)(bird->y + BIRD_HEIGHT/2 + sin(rad) * (BIRD_WIDTH/2 - 1));
        SDL_RenderDrawPoint(renderer, outline_x, outline_y);
    }
    
    // Bird eye
    draw_circle(renderer, bird->x + BIRD_WIDTH/2 + 5, bird->y + BIRD_HEIGHT/2 - 3, 3, WHITE);
    draw_circle(renderer, bird->x + BIRD_WIDTH/2 + 6, bird->y + BIRD_HEIGHT/2 - 3, 1, BLACK);
    
    // Bird beak
    SDL_SetRenderDrawColor(renderer, 255, 165, 0, 255); // Orange
    SDL_Point beak_points[] = {
        {(int)(bird->x + BIRD_WIDTH - 2), (int)(bird->y + BIRD_HEIGHT/2)},
        {(int)(bird->x + BIRD_WIDTH + 8), (int)(bird->y + BIRD_HEIGHT/2 - 2)},
        {(int)(bird->x + BIRD_WIDTH + 8), (int)(bird->y + BIRD_HEIGHT/2 + 2)}
    };
    SDL_RenderDrawLines(renderer, beak_points, 3);
}

void render_pipes(SDL_Renderer* renderer, Pipe* pipes) {
    for (int i = 0; i < 3; i++) {
        // Top pipe
        draw_rectangle(renderer, pipes[i].x, 0, PIPE_WIDTH, pipes[i].top_height, PIPE_GREEN);
        
        // Bottom pipe
        draw_rectangle(renderer, pipes[i].x, pipes[i].bottom_y, PIPE_WIDTH, 
                      WINDOW_HEIGHT - pipes[i].bottom_y, PIPE_GREEN);
        
        // Pipe caps (slightly wider)
        draw_rectangle(renderer, pipes[i].x - 5, pipes[i].top_height - 20, PIPE_WIDTH + 10, 20, PIPE_GREEN);
        draw_rectangle(renderer, pipes[i].x - 5, pipes[i].bottom_y, PIPE_WIDTH + 10, 20, PIPE_GREEN);
        
        // Pipe outlines
        SDL_SetRenderDrawColor(renderer, 0, 100, 0, 255); // Dark green
        
        // Top pipe outline
        SDL_Rect top_outline = {(int)pipes[i].x, 0, PIPE_WIDTH, (int)pipes[i].top_height};
        SDL_RenderDrawRect(renderer, &top_outline);
        
        // Bottom pipe outline
        SDL_Rect bottom_outline = {(int)pipes[i].x, (int)pipes[i].bottom_y, PIPE_WIDTH, 
                                  WINDOW_HEIGHT - (int)pipes[i].bottom_y};
        SDL_RenderDrawRect(renderer, &bottom_outline);
    }
}

void render_background(SDL_Renderer* renderer) {
    // Sky gradient
    for (int y = 0; y < WINDOW_HEIGHT - 100; y++) {
        float ratio = (float)y / (WINDOW_HEIGHT - 100);
        Uint8 r = (Uint8)(135 + ratio * 20);  // Light blue to slightly darker
        Uint8 g = (Uint8)(206 - ratio * 20);
        Uint8 b = (Uint8)(235 - ratio * 20);
        
        SDL_SetRenderDrawColor(renderer, r, g, b, 255);
        SDL_RenderDrawLine(renderer, 0, y, WINDOW_WIDTH, y);
    }
    
    // Ground
    draw_rectangle(renderer, 0, WINDOW_HEIGHT - 100, WINDOW_WIDTH, 100, GROUND_GREEN);
    
    // Ground pattern
    SDL_SetRenderDrawColor(renderer, 0, 100, 0, 255);
    for (int x = 0; x < WINDOW_WIDTH; x += 20) {
        SDL_RenderDrawLine(renderer, x, WINDOW_HEIGHT - 100, x, WINDOW_HEIGHT);
    }
}

void render_score(SDL_Renderer* renderer, int score) {
    // Simple score rendering using rectangles to form digits
    char score_str[16];
    sprintf(score_str, "%d", score);
    
    int digit_width = 20;
    int digit_height = 30;
    int start_x = WINDOW_WIDTH / 2 - (strlen(score_str) * digit_width) / 2;
    int start_y = 50;
    
    for (size_t i = 0; i < strlen(score_str); i++) {
        int digit = score_str[i] - '0';
        int x = start_x + (int)i * (digit_width + 5);
        
        // Draw digit using simple rectangles (basic 7-segment style)
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        
        switch (digit) {
            case 0:
                SDL_RenderDrawLine(renderer, x, start_y, x + digit_width, start_y); // top
                SDL_RenderDrawLine(renderer, x, start_y, x, start_y + digit_height); // left
                SDL_RenderDrawLine(renderer, x + digit_width, start_y, x + digit_width, start_y + digit_height); // right
                SDL_RenderDrawLine(renderer, x, start_y + digit_height, x + digit_width, start_y + digit_height); // bottom
                break;
            case 1:
                SDL_RenderDrawLine(renderer, x + digit_width, start_y, x + digit_width, start_y + digit_height); // right
                break;
            case 2:
                SDL_RenderDrawLine(renderer, x, start_y, x + digit_width, start_y); // top
                SDL_RenderDrawLine(renderer, x + digit_width, start_y, x + digit_width, start_y + digit_height/2); // top right
                SDL_RenderDrawLine(renderer, x, start_y + digit_height/2, x + digit_width, start_y + digit_height/2); // middle
                SDL_RenderDrawLine(renderer, x, start_y + digit_height/2, x, start_y + digit_height); // bottom left
                SDL_RenderDrawLine(renderer, x, start_y + digit_height, x + digit_width, start_y + digit_height); // bottom
                break;
            case 3:
                SDL_RenderDrawLine(renderer, x, start_y, x + digit_width, start_y); // top
                SDL_RenderDrawLine(renderer, x + digit_width, start_y, x + digit_width, start_y + digit_height); // right
                SDL_RenderDrawLine(renderer, x, start_y + digit_height/2, x + digit_width, start_y + digit_height/2); // middle
                SDL_RenderDrawLine(renderer, x, start_y + digit_height, x + digit_width, start_y + digit_height); // bottom
                break;
            case 4:
                SDL_RenderDrawLine(renderer, x, start_y, x, start_y + digit_height/2); // top left
                SDL_RenderDrawLine(renderer, x + digit_width, start_y, x + digit_width, start_y + digit_height); // right
                SDL_RenderDrawLine(renderer, x, start_y + digit_height/2, x + digit_width, start_y + digit_height/2); // middle
                break;
            case 5:
                SDL_RenderDrawLine(renderer, x, start_y, x + digit_width, start_y); // top
                SDL_RenderDrawLine(renderer, x, start_y, x, start_y + digit_height/2); // top left
                SDL_RenderDrawLine(renderer, x, start_y + digit_height/2, x + digit_width, start_y + digit_height/2); // middle
                SDL_RenderDrawLine(renderer, x + digit_width, start_y + digit_height/2, x + digit_width, start_y + digit_height); // bottom right
                SDL_RenderDrawLine(renderer, x, start_y + digit_height, x + digit_width, start_y + digit_height); // bottom
                break;
            case 6:
                SDL_RenderDrawLine(renderer, x, start_y, x + digit_width, start_y); // top
                SDL_RenderDrawLine(renderer, x, start_y, x, start_y + digit_height); // left
                SDL_RenderDrawLine(renderer, x, start_y + digit_height/2, x + digit_width, start_y + digit_height/2); // middle
                SDL_RenderDrawLine(renderer, x + digit_width, start_y + digit_height/2, x + digit_width, start_y + digit_height); // bottom right
                SDL_RenderDrawLine(renderer, x, start_y + digit_height, x + digit_width, start_y + digit_height); // bottom
                break;
            case 7:
                SDL_RenderDrawLine(renderer, x, start_y, x + digit_width, start_y); // top
                SDL_RenderDrawLine(renderer, x + digit_width, start_y, x + digit_width, start_y + digit_height); // right
                break;
            case 8:
                SDL_RenderDrawLine(renderer, x, start_y, x + digit_width, start_y); // top
                SDL_RenderDrawLine(renderer, x, start_y, x, start_y + digit_height); // left
                SDL_RenderDrawLine(renderer, x + digit_width, start_y, x + digit_width, start_y + digit_height); // right
                SDL_RenderDrawLine(renderer, x, start_y + digit_height/2, x + digit_width, start_y + digit_height/2); // middle
                SDL_RenderDrawLine(renderer, x, start_y + digit_height, x + digit_width, start_y + digit_height); // bottom
                break;
            case 9:
                SDL_RenderDrawLine(renderer, x, start_y, x + digit_width, start_y); // top
                SDL_RenderDrawLine(renderer, x, start_y, x, start_y + digit_height/2); // top left
                SDL_RenderDrawLine(renderer, x + digit_width, start_y, x + digit_width, start_y + digit_height); // right
                SDL_RenderDrawLine(renderer, x, start_y + digit_height/2, x + digit_width, start_y + digit_height/2); // middle
                SDL_RenderDrawLine(renderer, x, start_y + digit_height, x + digit_width, start_y + digit_height); // bottom
                break;
        }
    }
}

void render_game_over(SDL_Renderer* renderer) {
    // Semi-transparent overlay
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 128);
    SDL_Rect overlay = {0, 0, WINDOW_WIDTH, WINDOW_HEIGHT};
    SDL_RenderFillRect(renderer, &overlay);
    
    // Game Over text (simple rectangle representation)
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    
    // "GAME OVER" text area
    int text_width = 300;
    int text_height = 60;
    int text_x = (WINDOW_WIDTH - text_width) / 2;
    int text_y = WINDOW_HEIGHT / 2 - 50;
    
    SDL_Rect text_bg = {text_x - 10, text_y - 10, text_width + 20, text_height + 20};
    SDL_RenderDrawRect(renderer, &text_bg);
    
    // Simple "GAME OVER" representation
    for (int i = 0; i < 5; i++) {
        SDL_RenderDrawLine(renderer, text_x + i * 15, text_y + 10, text_x + i * 15 + 10, text_y + 10);
        SDL_RenderDrawLine(renderer, text_x + i * 15, text_y + 30, text_x + i * 15 + 10, text_y + 30);
    }
    
    // "Press SPACE to restart" text
    int restart_y = text_y + 80;
    for (int i = 0; i < 3; i++) {
        SDL_RenderDrawLine(renderer, text_x + i * 20, restart_y, text_x + i * 20 + 15, restart_y);
    }
    
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE);
}

void render_game(Game* game) {
    // Clear screen
    SDL_SetRenderDrawColor(game->renderer, 135, 206, 235, 255); // Sky blue
    SDL_RenderClear(game->renderer);
    
    // Render background
    render_background(game->renderer);
    
    // Render pipes
    render_pipes(game->renderer, game->pipes);
    
    // Render bird
    if (game->bird.is_alive || !game->game_over) {
        render_bird(game->renderer, &game->bird);
    }
    
    // Render score
    render_score(game->renderer, game->score);
    
    // Render game over screen
    if (game->game_over) {
        render_game_over(game->renderer);
    }
    
    // Present the frame
    SDL_RenderPresent(game->renderer);
}