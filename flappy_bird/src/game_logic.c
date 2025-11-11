/*
 * ==================================================================
 * FLAPPY BIRD CTF - GAME LOGIC MODULE
 * ==================================================================
 * 
 * This module implements the core game mechanics for the Flappy Bird CTF:
 * - Bird physics (gravity, jumping, collision)
 * - Pipe obstacle management and movement
 * - Scoring system
 * - CTF challenge trigger at level 5
 * - Game state management
 * 
 * GAME MECHANICS:
 * - Bird constantly falls due to gravity
 * - Player can make bird jump with spacebar
 * - Pipes move from right to left across screen
 * - Score increases when bird passes through pipes
 * - Game ends on collision with pipes or boundaries
 * - CTF challenge activates when score reaches 5
 * 
 * Author: CTF Team
 * Version: 1.0
 * ==================================================================
 */

#include "flappy_bird.h"

/* ================================================================== */
/* GAME PHYSICS AND MECHANICS CONSTANTS                              */
/* ================================================================== */

// Pipe generation boundaries
#define MIN_PIPE_HEIGHT 100                    // Minimum height for top pipe
#define PIPE_HEIGHT_RANGE (WINDOW_HEIGHT - PIPE_GAP - 200)  // Range for random pipe heights

// Collision detection margins (for fine-tuning hit detection)
#define COLLISION_MARGIN 0                     // Additional margin for collision detection

/* ================================================================== */
/* MAIN GAME UPDATE FUNCTION                                          */
/* ================================================================== */

/**
 * Update all game logic for one frame
 * 
 * This function is called every frame to update the game state.
 * It handles all game mechanics including:
 * - Bird physics simulation
 * - Pipe movement and recycling
 * - Collision detection
 * - Score tracking
 * - CTF challenge triggering
 * 
 * The function is organized into logical sections for maintainability.
 * Each section handles a specific aspect of the game mechanics.
 * 
 * @param game Pointer to the main game state structure
 */
void update_game(Game* game) {
    // Skip all updates if the game is over
    // This prevents continued simulation after collision
    if (game->game_over) {
        return;
    }

    /* ============================================================ */
    /* BIRD PHYSICS SIMULATION                                     */
    /* ============================================================ */

    // Only update bird physics if the bird is still alive
    if (game->bird.is_alive) {
        // Apply gravitational acceleration to bird's vertical velocity
        // This creates the constant downward pull that requires player input
        game->bird.velocity_y += GRAVITY;
        
        // Update bird's vertical position based on current velocity
        // Positive velocity = moving down, negative velocity = moving up
        game->bird.y += game->bird.velocity_y;

        /* -------------------- BOUNDARY COLLISION CHECK -------------------- */
        
        // Check if bird hit the ground (bottom boundary)
        // Check if bird hit the ceiling (top boundary)
        // Note: We subtract BIRD_HEIGHT to check the bottom edge of the bird
        if (game->bird.y <= 0 || game->bird.y >= WINDOW_HEIGHT - BIRD_HEIGHT) {
            game->bird.is_alive = false;
            game->game_over = true;
            printf("[GAME] Bird hit boundary! Game Over.\n");
        }
    }

    /* ============================================================ */
    /* PIPE OBSTACLE MANAGEMENT                                    */
    /* ============================================================ */

    // Process each of the 3 pipes in the game
    // We use 3 pipes that cycle: as one goes off-screen, it's repositioned
    for (int pipe_index = 0; pipe_index < 3; pipe_index++) {
        /* -------------------- PIPE MOVEMENT -------------------- */
        
        // Move the current pipe to the left at constant speed
        // This creates the illusion that the bird is flying forward
        game->pipes[pipe_index].x -= PIPE_SPEED;

        /* -------------------- PIPE RECYCLING -------------------- */
        
        // Check if pipe has completely moved off the left side of screen
        if (game->pipes[pipe_index].x + PIPE_WIDTH < 0) {
            // Reposition pipe to the right side of screen for recycling
            game->pipes[pipe_index].x = WINDOW_WIDTH + PIPE_SPAWN_DISTANCE - PIPE_WIDTH;
            
            // Generate new random height for the top pipe
            // This creates variety in the obstacle course
            game->pipes[pipe_index].top_height = MIN_PIPE_HEIGHT + 
                (rand() % PIPE_HEIGHT_RANGE);
            
            // Calculate bottom pipe position based on top pipe and gap
            game->pipes[pipe_index].bottom_y = game->pipes[pipe_index].top_height + PIPE_GAP;
            
            // Reset the "passed" flag for scoring
            game->pipes[pipe_index].passed = false;
            
            printf("[GAME] Pipe %d recycled at x=%.1f, top_height=%.1f\n", 
                   pipe_index, game->pipes[pipe_index].x, game->pipes[pipe_index].top_height);
        }

        /* -------------------- SCORING SYSTEM -------------------- */
                // Check if bird has successfully passed through this pipe

        // Only award points once per pipe (using the 'passed' flag)
        if (!game->pipes[pipe_index].passed && 
            game->bird.x > game->pipes[pipe_index].x + PIPE_WIDTH) {
            
            // Mark pipe as passed to prevent double-scoring
            game->pipes[pipe_index].passed = true;
            
            // Increment player's score
            game->score++;
            
            printf("[GAME] Score increased! Current score: %d\n", game->score);

            /* -------------------- CTF CHALLENGE TRIGGER -------------------- */
            
            // Check if player has reached level 5 and CTF challenge hasn't been triggered yet
            if (game->score == 5 && !game->network_triggered) {
                printf("\n");
                printf("================================================================\n");
                printf("🎉 LEVEL 5 REACHED! INITIATING CTF CHALLENGE! 🎉\n");
                printf("================================================================\n");
                
                // Set flag to prevent multiple triggers
                game->network_triggered = true;
                
                // Attempt to trigger the network challenge
                bool challenge_result = trigger_network_challenge(
                    game->score, 
                    game->bird.x, 
                    game->bird.y
                );
                
                // Log the result of the challenge attempt
                if (challenge_result) {
                    printf("[GAME] CTF challenge protocol completed successfully!\n");
                } else {
                    printf("[GAME] CTF challenge failed to execute - check network connection\n");
                    printf("[GAME] Make sure the CTF server is running and accessible\n");
                }
                
                printf("================================================================\n");
            }
        }

        /* -------------------- COLLISION DETECTION -------------------- */
        
        // Only check collisions if bird is still alive
        if (game->bird.is_alive) {
            // Check collision with top pipe (upper obstacle)
            bool top_pipe_collision = check_collision(
                game->bird.x, game->bird.y, BIRD_WIDTH, BIRD_HEIGHT,           // Bird rectangle
                game->pipes[pipe_index].x, 0, PIPE_WIDTH, game->pipes[pipe_index].top_height  // Top pipe rectangle
            );
            
            // Check collision with bottom pipe (lower obstacle)
            bool bottom_pipe_collision = check_collision(
                game->bird.x, game->bird.y, BIRD_WIDTH, BIRD_HEIGHT,           // Bird rectangle
                game->pipes[pipe_index].x, game->pipes[pipe_index].bottom_y,   // Bottom pipe rectangle
                PIPE_WIDTH, WINDOW_HEIGHT - game->pipes[pipe_index].bottom_y
            );
            
            // If either collision occurred, end the game
            if (top_pipe_collision || bottom_pipe_collision) {
                game->bird.is_alive = false;
                game->game_over = true;
                
                printf("[GAME] Bird collided with pipe %d! Game Over.\n", pipe_index);
                printf("[GAME] Final score: %d\n", game->score);
                
                // Provide feedback based on score achieved
                if (game->score >= 5) {
                    printf("[GAME] Congratulations! You completed the CTF challenge!\n");
                } else {
                    printf("[GAME] Try to reach score 5 to unlock the CTF challenge!\n");
                }
            }
        }
    }
}

/* ================================================================== */
/* UTILITY FUNCTIONS                                                 */
/* ================================================================== */

/**
 * Check collision between two rectangular areas
 * 
 * This function implements Axis-Aligned Bounding Box (AABB) collision detection.
 * It's the standard algorithm for detecting overlaps between rectangles.
 * 
 * The algorithm works by checking if the rectangles are separated along
 * either the X or Y axis. If they're not separated on both axes, they overlap.
 * 
 * ALGORITHM:
 * Two rectangles overlap if ALL of these conditions are true:
 * - Left edge of rect1 is left of right edge of rect2
 * - Right edge of rect1 is right of left edge of rect2  
 * - Top edge of rect1 is above bottom edge of rect2
 * - Bottom edge of rect1 is below top edge of rect2
 * 
 * @param x1 X coordinate of first rectangle's top-left corner
 * @param y1 Y coordinate of first rectangle's top-left corner
 * @param w1 Width of first rectangle
 * @param h1 Height of first rectangle
 * @param x2 X coordinate of second rectangle's top-left corner
 * @param y2 Y coordinate of second rectangle's top-left corner
 * @param w2 Width of second rectangle
 * @param h2 Height of second rectangle
 * @return true if rectangles overlap, false if they don't touch
 */
bool check_collision(float x1, float y1, float w1, float h1, 
                    float x2, float y2, float w2, float h2) {
    
    // Apply collision margin if needed (currently 0 for precise detection)
    x1 += COLLISION_MARGIN;
    y1 += COLLISION_MARGIN;
    w1 -= 2 * COLLISION_MARGIN;
    h1 -= 2 * COLLISION_MARGIN;
    
    // Check for overlap using AABB algorithm
    bool x_overlap = (x1 < x2 + w2) && (x1 + w1 > x2);
    bool y_overlap = (y1 < y2 + h2) && (y1 + h1 > y2);
    
    // Collision occurs only if there's overlap on both axes
    return x_overlap && y_overlap;
}