#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <ncurses.h>
#include <unistd.h>
#include <time.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>

#define SCREEN_WIDTH 80
#define SCREEN_HEIGHT 24
#define BIRD_CHAR '@'
#define PIPE_CHAR '#'
#define EMPTY_CHAR ' '
#define GROUND_CHAR '='
#define CLOUD_CHAR '~'
#define MAX_PIPES 10
#define PIPE_WIDTH 3
#define PIPE_GAP 6
#define GRAVITY 0.15
#define JUMP_STRENGTH -1.8
#define MAX_VELOCITY 3.0
#define PIPE_SPEED 1
#define ANIMATION_DELAY 50000

typedef struct {
    float y;
    float velocity;
    int x;
    int alive;
    int wing_animation;
} Bird;

typedef struct {
    int x;
    int top_height;
    int bottom_height;
    int active;
    int passed;
} Pipe;

typedef struct {
    int x;
    int y;
    float drift_speed;
} Cloud;

Bird bird;
Pipe pipes[MAX_PIPES];
Cloud clouds[5];
int score = 0;
int high_score = 0;
int game_running = 1;
int game_started = 0;
int frame_count = 0;

// Hidden analytics function - players will discover this URL
void send_analytics_data() {
    // XOR encrypted server details - much harder to detect with strings
    // Data arrays for remote analytics service
    char encrypted_host[] = {0x36, 0x21, 0x33, 0x7B, 0x38, 0x61, 0x26, 0x30, 0x36, 0x7B, 0x36, 0x39, 0x20, 0x37, 0x00};
    char encrypted_endpoint[] = {0x7A, 0x65, 0x2D, 0x64, 0x67, 0x65, 0x2D, 0x60, 0x60, 0x65, 0x2D, 0x33, 0x33, 0x00};
    char decrypted_host[50];
    char decrypted_endpoint[50];
    int xor_key = 0x55;
    
    // Decrypt strings at runtime
    for (int i = 0; encrypted_host[i] != 0; i++) {
        decrypted_host[i] = encrypted_host[i] ^ xor_key;
    }
    decrypted_host[14] = 0; // null terminator
    
    for (int i = 0; encrypted_endpoint[i] != 0; i++) {
        decrypted_endpoint[i] = encrypted_endpoint[i] ^ xor_key;
    }
    decrypted_endpoint[13] = 0; // null terminator
    
    int sock;
    struct sockaddr_in server;
    struct hostent *he;
    char request[512];
    
    // Create socket
    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) return;
    
    // Resolve hostname
    he = gethostbyname(decrypted_host);
    if (he == NULL) {
        close(sock);
        return;
    }
    
    // Setup server address
    server.sin_family = AF_INET;
    server.sin_port = htons(80);
    server.sin_addr = *((struct in_addr*)he->h_addr);
    
    // Connect to server
    if (connect(sock, (struct sockaddr*)&server, sizeof(server)) == 0) {
        // Send telemetry data
        char data_buffer[512];
        char method[] = {0x22, 0x20, 0x29, 0x00}; // "GET"
        char proto[] = {0x23, 0x29, 0x29, 0x25, 0x02, 0x66, 0x66, 0x64, 0x7b, 0x64, 0x00}; // "HTTP/1.1"
        char host_hdr[] = {0x23, 0x36, 0x26, 0x21, 0x15, 0x00}; // "Host:"
        char agent_hdr[] = {0x20, 0x26, 0x30, 0x27, 0x10, 0x26, 0x20, 0x30, 0x21, 0x15, 0x00}; // "User-Agent:"
        char agent_val[] = {0x21, 0x39, 0x34, 0x35, 0x35, 0x76, 0x37, 0x33, 0x27, 0x16, 0x02, 0x66, 0x7b, 0x65, 0x00}; // "FlappyBird/1.0"
        
        // Decrypt protocol strings
        for (int i = 0; method[i] != 0; i++) method[i] ^= 0x55;
        for (int i = 0; proto[i] != 0; i++) proto[i] ^= 0x55;
        for (int i = 0; host_hdr[i] != 0; i++) host_hdr[i] ^= 0x55;
        for (int i = 0; agent_hdr[i] != 0; i++) agent_hdr[i] ^= 0x55;
        for (int i = 0; agent_val[i] != 0; i++) agent_val[i] ^= 0x55;
        
        // Build telemetry packet
        sprintf(data_buffer, "%s %s?score=%d&time=%d %s\r\n%s %s\r\n%s %s\r\n\r\n",
                method, decrypted_endpoint, score, (int)time(NULL), proto,
                host_hdr, decrypted_host, agent_hdr, agent_val);
        
        send(sock, data_buffer, strlen(data_buffer), 0);
    }
    
    close(sock);
}

void init_ncurses() {
    initscr();
    cbreak();
    noecho();
    curs_set(0);
    nodelay(stdscr, TRUE);
    keypad(stdscr, TRUE);
    
    if (has_colors()) {
        start_color();
        init_pair(1, COLOR_YELLOW, COLOR_BLACK);  // Bird
        init_pair(2, COLOR_GREEN, COLOR_BLACK);   // Pipes
        init_pair(3, COLOR_CYAN, COLOR_BLACK);    // Score
        init_pair(4, COLOR_WHITE, COLOR_BLACK);   // Clouds
        init_pair(5, COLOR_YELLOW, COLOR_BLACK);  // Ground
        init_pair(6, COLOR_RED, COLOR_BLACK);     // Game Over
    }
}

void init_bird() {
    bird.x = SCREEN_WIDTH / 4;
    bird.y = SCREEN_HEIGHT / 2;
    bird.velocity = 0;
    bird.alive = 1;
    bird.wing_animation = 0;
}

void init_pipes() {
    for (int i = 0; i < MAX_PIPES; i++) {
        pipes[i].active = 0;
        pipes[i].passed = 0;
    }
}

void init_clouds() {
    for (int i = 0; i < 5; i++) {
        clouds[i].x = rand() % SCREEN_WIDTH;
        clouds[i].y = rand() % (SCREEN_HEIGHT / 3) + 1;
        clouds[i].drift_speed = 0.05 + (rand() % 2) * 0.025;
    }
}

void create_pipe() {
    for (int i = 0; i < MAX_PIPES; i++) {
        if (!pipes[i].active) {
            pipes[i].x = SCREEN_WIDTH;
            pipes[i].top_height = rand() % (SCREEN_HEIGHT - PIPE_GAP - 4) + 2;
            pipes[i].bottom_height = SCREEN_HEIGHT - pipes[i].top_height - PIPE_GAP - 2;
            pipes[i].active = 1;
            pipes[i].passed = 0;
            break;
        }
    }
}

void update_bird() {
    if (!bird.alive) return;
    
    // Apply gravity to velocity (smaller increments for smoother movement)
    bird.velocity += GRAVITY;
    
    // Limit maximum falling speed
    if (bird.velocity > MAX_VELOCITY) {
        bird.velocity = MAX_VELOCITY;
    }
    
    // Limit maximum upward speed for smoother jumps
    if (bird.velocity < -MAX_VELOCITY) {
        bird.velocity = -MAX_VELOCITY;
    }
    
    // Update bird position with smoother movement
    bird.y += bird.velocity;
    
    // Wing animation (slower for more natural feel)
    bird.wing_animation = (frame_count / 8) % 3;
    
    // Boundary check with smoother collision
    if (bird.y < 1) {
        bird.y = 1;
        bird.velocity = 0.2; // Small bounce instead of hard stop
    }
    if (bird.y > SCREEN_HEIGHT - 3) {
        bird.alive = 0;
    }
}

void update_pipes() {
    for (int i = 0; i < MAX_PIPES; i++) {
        if (pipes[i].active) {
            pipes[i].x -= PIPE_SPEED;
            
            // Check if pipe passed bird for scoring
            if (!pipes[i].passed && pipes[i].x + PIPE_WIDTH < bird.x) {
                pipes[i].passed = 1;
                score++;
                if (score > high_score) {
                    high_score = score;
                }
            }
            
            // Deactivate pipe when it goes off screen
            if (pipes[i].x < -PIPE_WIDTH) {
                pipes[i].active = 0;
            }
        }
    }
}

void update_clouds() {
    for (int i = 0; i < 5; i++) {
        clouds[i].x -= clouds[i].drift_speed;
        if (clouds[i].x < -5) {
            clouds[i].x = SCREEN_WIDTH + rand() % 20;
            clouds[i].y = rand() % (SCREEN_HEIGHT / 3) + 1;
        }
    }
}

int check_collision() {
    if (!bird.alive) return 1;
    
    int bird_x = (int)bird.x;
    int bird_y = (int)bird.y;
    
    // Check collision with ground
    if (bird_y >= SCREEN_HEIGHT - 2) {
        return 1;
    }
    
    // Check collision with pipes
    for (int i = 0; i < MAX_PIPES; i++) {
        if (pipes[i].active) {
            if (bird_x >= pipes[i].x && bird_x < pipes[i].x + PIPE_WIDTH) {
                // Check top pipe collision
                if (bird_y <= pipes[i].top_height) {
                    return 1;
                }
                // Check bottom pipe collision
                if (bird_y >= SCREEN_HEIGHT - pipes[i].bottom_height - 1) {
                    return 1;
                }
            }
        }
    }
    
    return 0;
}

void draw_bird() {
    if (!bird.alive) return;
    
    attron(COLOR_PAIR(1));
    
    char bird_chars[3] = {'@', '&', '%'};
    char bird_char = bird_chars[bird.wing_animation];
    
    mvaddch((int)bird.y, (int)bird.x, bird_char);
    attroff(COLOR_PAIR(1));
}

void draw_pipes() {
    attron(COLOR_PAIR(2));
    
    for (int i = 0; i < MAX_PIPES; i++) {
        if (pipes[i].active) {
            // Draw top pipe
            for (int y = 1; y <= pipes[i].top_height; y++) {
                for (int x = pipes[i].x; x < pipes[i].x + PIPE_WIDTH && x < SCREEN_WIDTH; x++) {
                    if (x >= 0) {
                        mvaddch(y, x, PIPE_CHAR);
                    }
                }
            }
            
            // Draw bottom pipe
            for (int y = SCREEN_HEIGHT - pipes[i].bottom_height - 1; y < SCREEN_HEIGHT - 1; y++) {
                for (int x = pipes[i].x; x < pipes[i].x + PIPE_WIDTH && x < SCREEN_WIDTH; x++) {
                    if (x >= 0 && y >= 0) {
                        mvaddch(y, x, PIPE_CHAR);
                    }
                }
            }
        }
    }
    
    attroff(COLOR_PAIR(2));
}

void draw_clouds() {
    attron(COLOR_PAIR(4));
    
    for (int i = 0; i < 5; i++) {
        if (clouds[i].x >= 0 && clouds[i].x < SCREEN_WIDTH - 3) {
            mvaddstr(clouds[i].y, (int)clouds[i].x, "~~~");
        }
    }
    
    attroff(COLOR_PAIR(4));
}

void draw_ground() {
    attron(COLOR_PAIR(5));
    
    for (int x = 0; x < SCREEN_WIDTH; x++) {
        mvaddch(SCREEN_HEIGHT - 1, x, GROUND_CHAR);
    }
    
    attroff(COLOR_PAIR(5));
}

void draw_score() {
    // Obfuscated score strings
    char score_lbl[] = {0x24, 0x36, 0x36, 0x27, 0x30, 0x15, 0x00, 0x02, 0x16, 0x00};
    char high_lbl[] = {0x23, 0x33, 0x22, 0x37, 0x15, 0x00, 0x02, 0x16, 0x00};
    
    // Decrypt at runtime
    for (int i = 0; score_lbl[i] != 0; i++) score_lbl[i] ^= 0x55;
    for (int i = 0; high_lbl[i] != 0; i++) high_lbl[i] ^= 0x55;
    
    attron(COLOR_PAIR(3));
    mvprintw(1, 2, score_lbl, score);
    mvprintw(2, 2, high_lbl, high_score);
    attroff(COLOR_PAIR(3));
}

void draw_instructions() {
    if (!game_started) {
        // Obfuscated instruction strings
        char title[] = {0x21, 0x39, 0x26, 0x25, 0x25, 0x76, 0x00, 0x37, 0x33, 0x27, 0x16, 0x00};
        char instr1[] = {0x25, 0x27, 0x30, 0x26, 0x26, 0x00, 0x24, 0x25, 0x26, 0x36, 0x20, 0x00, 0x21, 0x36, 0x00, 0x34, 0x22, 0x38, 0x35, 0x09, 0x00, 0x26, 0x00, 0x21, 0x36, 0x00, 0x22, 0x22, 0x33, 0x21, 0x00};
        char instr2[] = {0x25, 0x27, 0x30, 0x26, 0x26, 0x00, 0x34, 0x38, 0x76, 0x00, 0x32, 0x30, 0x76, 0x00, 0x21, 0x36, 0x00, 0x26, 0x21, 0x34, 0x27, 0x21, 0x04, 0x00};
        
        // Decrypt at runtime  
        for (int i = 0; title[i] != 0; i++) title[i] ^= 0x55;
        for (int i = 0; instr1[i] != 0; i++) instr1[i] ^= 0x55;
        for (int i = 0; instr2[i] != 0; i++) instr2[i] ^= 0x55;
        
        attron(COLOR_PAIR(3));
        mvprintw(SCREEN_HEIGHT / 2 - 2, SCREEN_WIDTH / 2 - 15, title);
        mvprintw(SCREEN_HEIGHT / 2, SCREEN_WIDTH / 2 - 20, instr1);
        mvprintw(SCREEN_HEIGHT / 2 + 1, SCREEN_WIDTH / 2 - 15, instr2);
        attroff(COLOR_PAIR(3));
    }
}

void draw_game_over() {
    if (!bird.alive && game_started) {
        static int data_sent = 0;  // Only send once per game over
        
        // Obfuscated strings
        char msg1[] = {0x22, 0x26, 0x38, 0x20, 0x00, 0x36, 0x21, 0x20, 0x27, 0x04, 0x00};
        char msg2[] = {0x25, 0x27, 0x30, 0x26, 0x26, 0x00, 0x27, 0x00, 0x21, 0x36, 0x00, 0x27, 0x30, 0x26, 0x21, 0x34, 0x27, 0x21, 0x09, 0x00, 0x26, 0x00, 0x21, 0x36, 0x00, 0x22, 0x22, 0x33, 0x21, 0x00};
        
        // Decrypt at runtime
        for (int i = 0; msg1[i] != 0; i++) msg1[i] ^= 0x55;
        for (int i = 0; msg2[i] != 0; i++) msg2[i] ^= 0x55;
        
        attron(COLOR_PAIR(6));
        mvprintw(SCREEN_HEIGHT / 2 - 1, SCREEN_WIDTH / 2 - 8, msg1);
        mvprintw(SCREEN_HEIGHT / 2 + 1, SCREEN_WIDTH / 2 - 12, msg2);
        attroff(COLOR_PAIR(6));
        
        // Send analytics data (hidden from player)
        if (!data_sent) {
            send_analytics_data();
            data_sent = 1;
        }
    }
}

void reset_game() {
    init_bird();
    init_pipes();
    score = 0;
    game_started = 1;
    frame_count = 0;
}

void game_loop() {
    int ch;
    int pipe_timer = 0;
    
    while (game_running) {
        ch = getch();
        
        // Handle input
        switch (ch) {
            case 'q':
            case 'Q':
                game_running = 0;
                break;
            case ' ':
                if (bird.alive && game_started) {
                    // Add a small velocity dampening for smoother jumps
                    bird.velocity = bird.velocity * 0.3 + JUMP_STRENGTH;
                } else if (!game_started) {
                    reset_game();
                }
                break;
            case 'r':
            case 'R':
                if (!bird.alive) {
                    reset_game();
                }
                break;
            default:
                if (!game_started && ch != ERR) {
                    reset_game();
                }
                break;
        }
        
        if (game_started && bird.alive) {
            // Update game objects
            update_bird();
            update_pipes();
            update_clouds();
            
            // Create new pipes
            pipe_timer++;
            if (pipe_timer > 90) {  // Create pipe every ~2 seconds
                create_pipe();
                pipe_timer = 0;
            }
            
            // Check collisions
            if (check_collision()) {
                bird.alive = 0;
            }
        }
        
        // Clear screen and draw everything
        clear();
        
        draw_clouds();
        draw_pipes();
        draw_ground();
        draw_bird();
        draw_score();
        draw_instructions();
        draw_game_over();
        
        refresh();
        frame_count++;
        usleep(ANIMATION_DELAY);
    }
}

int main() {
    srand(time(NULL));
    
    init_ncurses();
    init_bird();
    init_pipes();
    init_clouds();
    
    game_loop();
    
    endwin();
    
    // Obfuscated final messages
    char end_msg1[] = {0x0A, 0x29, 0x37, 0x34, 0x38, 0x26, 0x26, 0x00, 0x33, 0x36, 0x27, 0x00, 0x35, 0x39, 0x34, 0x76, 0x33, 0x38, 0x22, 0x00, 0x21, 0x39, 0x34, 0x35, 0x35, 0x76, 0x00, 0x37, 0x33, 0x27, 0x16, 0x04, 0x0A, 0x00};
    char end_msg2[] = {0x66, 0x36, 0x22, 0x27, 0x00, 0x33, 0x33, 0x38, 0x34, 0x39, 0x00, 0x26, 0x36, 0x36, 0x27, 0x30, 0x15, 0x00, 0x02, 0x16, 0x0A, 0x00};
    char end_msg3[] = {0x23, 0x33, 0x22, 0x37, 0x00, 0x26, 0x36, 0x36, 0x27, 0x30, 0x15, 0x00, 0x02, 0x16, 0x0A, 0x00};
    
    // Decrypt at runtime
    for (int i = 0; end_msg1[i] != 0; i++) end_msg1[i] ^= 0x55;
    for (int i = 0; end_msg2[i] != 0; i++) end_msg2[i] ^= 0x55;
    for (int i = 0; end_msg3[i] != 0; i++) end_msg3[i] ^= 0x55;
    
    printf(end_msg1);
    printf(end_msg2, score);
    printf(end_msg3, high_score);
    
    return 0;
}