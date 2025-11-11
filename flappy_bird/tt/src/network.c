#include "flappy_bird.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>

#ifdef CTF_BUILD
    #define CTF_LOG(...) ((void)0)
#else
    #define CTF_LOG(...) printf(__VA_ARGS__)
#endif

#define SERVER_PORT 1337
#define MAX_BUFFER_SIZE 256
#define PROTOCOL_ROUNDS 3
#define CHALLENGE_TIMEOUT_MS 5000
#define ROUND1_MULTIPLIER 0x1337u
#define ROUND1_XOR_KEY 0xDEADBEEFu
#define ROUND2_ROTATE_BITS 5
#define ROUND2_ADD_CONSTANT 0xCAFEBABEu
#define ROUND3_INITIAL_XOR 0x31337u
#define ROUND3_MIXING_ITERATIONS 16
#define ROUND3_MIXING_CONSTANT 0xA5A5A5A5u

static void decode_server_ip(char* buffer) {
    unsigned char encoded[] = {0x9B, 0x9E, 0x98, 0x84, 0x93, 0x99, 0x84, 0x9B, 0x9A, 0x99, 0x84, 0x9B, 0x92, 0x98, 0x00};
    unsigned char key = 0xAA;
    
    for (int i = 0; encoded[i] != 0x00; i++) {
        buffer[i] = encoded[i] ^ key;
    }
    buffer[15] = '\0';
}

static bool is_debugging_safe(void) {
    FILE* proc_status = fopen("/proc/self/status", "r");
    if (!proc_status) {
        return true;
    }

    char line_buffer[256];
    bool is_safe = true;

    while (fgets(line_buffer, sizeof(line_buffer), proc_status)) {
        if (strncmp(line_buffer, "TracerPid:", 10) == 0) {
            int tracer_pid = atoi(line_buffer + 10);
            is_safe = (tracer_pid == 0);
            break;
        }
    }

    fclose(proc_status);
    return is_safe;
}

static void get_server_connection_info(int score, float bird_x, float bird_y, 
                                     char* out_ip, int* out_port) {
    (void)score;
    (void)bird_x; 
    (void)bird_y;
    
    decode_server_ip(out_ip);
    *out_port = SERVER_PORT;
}

static unsigned int compute_challenge_response(unsigned int challenge, int round) {
    unsigned int result = challenge;
    
    switch (round) {
        case 1:
            result = (result * ROUND1_MULTIPLIER) ^ ROUND1_XOR_KEY;
            break;
            
        case 2:
            result = ((result << ROUND2_ROTATE_BITS) | (result >> (32 - ROUND2_ROTATE_BITS)));
            result += ROUND2_ADD_CONSTANT;
            break;
            
        case 3:
            result ^= ROUND3_INITIAL_XOR;
            
            for (int i = 0; i < ROUND3_MIXING_ITERATIONS; i++) {
                result = (result << 1) ^ (result >> 31);
                result ^= (unsigned int)(i * ROUND3_MIXING_CONSTANT);
            }
            break;
            
        default:
            result += 42u;
            break;
    }
    
    return result & 0xFFFFFFFFu;
}

bool trigger_network_challenge(int score, float bird_x, float bird_y) {
    
    if (score != 3) {
        return false;
    }
    
    CTF_LOG("High score achieved! Connecting to server...\n");
    
    if (!is_debugging_safe()) {
        CTF_LOG("Error: Debugging detected\n");
        return false;
    }
    
    CTF_LOG("Validation passed\n");
    
    char server_ip[16] = {0};
    int server_port = 0;
    get_server_connection_info(score, bird_x, bird_y, server_ip, &server_port);
    
    CTF_LOG("Connecting to %s:%d\n", server_ip, server_port);
    
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) {
        CTF_LOG("Socket creation failed: %s\n", strerror(errno));
        return false;
    }
    
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((uint16_t)server_port);
    
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        CTF_LOG("Invalid IP address: %s\n", server_ip);
        close(socket_fd);
        return false;
    }
    
    if (connect(socket_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        CTF_LOG("Connection failed: %s\n", strerror(errno));
        close(socket_fd);
        return false;
    }
    
    CTF_LOG("Connected successfully!\n");
    
    char protocol_buffer[MAX_BUFFER_SIZE];
    
    for (int current_round = 1; current_round <= PROTOCOL_ROUNDS; current_round++) {
        CTF_LOG("Round %d\n", current_round);
        
        ssize_t bytes_received = recv(socket_fd, protocol_buffer, sizeof(protocol_buffer) - 1, 0);
        
        if (bytes_received <= 0) {
            CTF_LOG("Failed to receive data for round %d\n", current_round);
            close(socket_fd);
            return false;
        }
        
        protocol_buffer[bytes_received] = '\0';
        
        CTF_LOG("Received: %s", protocol_buffer);
        
        unsigned int challenge_value = 0;
        
        int parse_result = sscanf(protocol_buffer, "CHALLENGE_%*d: %u", &challenge_value);
        
        if (parse_result != 1) {
            CTF_LOG("Invalid data format\n");
            close(socket_fd);
            return false;
        }
        
        CTF_LOG("Processing: %u\n", challenge_value);
        
        unsigned int response_value = compute_challenge_response(challenge_value, current_round);
        
        CTF_LOG("Responding: %u\n", response_value);
        
        int message_length = snprintf(protocol_buffer, sizeof(protocol_buffer), 
                                    "RESPONSE_%d: %u\n", current_round, response_value);
        
        if (message_length >= (int)sizeof(protocol_buffer)) {
            CTF_LOG("Response too long\n");
            close(socket_fd);
            return false;
        }
        
        ssize_t bytes_sent = send(socket_fd, protocol_buffer, (size_t)message_length, 0);
        
        if (bytes_sent != message_length) {
            CTF_LOG("Send failed\n");
            close(socket_fd);
            return false;
        }
        
        CTF_LOG("Sent: %s", protocol_buffer);
    }
    
    CTF_LOG("All rounds completed\n");
    
    ssize_t final_bytes = recv(socket_fd, protocol_buffer, sizeof(protocol_buffer) - 1, 0);
    
    if (final_bytes > 0) {
        protocol_buffer[final_bytes] = '\0';
        
        CTF_LOG("\n");
        CTF_LOG("===============================================\n");
        CTF_LOG("                RESULT                        \n"); 
        CTF_LOG("===============================================\n");
        CTF_LOG("%s\n", protocol_buffer);
        CTF_LOG("===============================================\n");
        
        if (strstr(protocol_buffer, "VOIDB0X{") != NULL || strstr(protocol_buffer, "SUCCESS") != NULL) {
        }
    } else {
        CTF_LOG("No response received\n");
    }
    
    close(socket_fd);
    CTF_LOG("Connection closed\n");
    
    return true;
}
