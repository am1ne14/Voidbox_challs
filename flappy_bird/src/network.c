/*
 * ==================================================================
 * FLAPPY BIRD CTF - NETWORK CHALLENGE MODULE
 * ==================================================================
 * 
 * This module implements the network challenge component of the Flappy Bird CTF.
 * When a player reaches level 5 (score = 5), this module automatically:
 * 
 * 1. Connects to a remote CTF server
 * 2. Performs a 3-round challenge-response authentication protocol  
 * 3. Displays the retrieved flag if successful
 * 
 * SECURITY FEATURES:
 * - Anti-debugging protection to prevent easy reverse engineering
 * - Challenge-response protocol prevents replay attacks
 * - Multiple rounds with different crypto algorithms for complexity
 * 
 * PROTOCOL OVERVIEW:
 * Server sends: "CHALLENGE_N: <number>"
 * Client sends: "RESPONSE_N: <computed_response>"
 * After 3 successful rounds, server sends flag
 * 
 * CHALLENGE ALGORITHMS:
 * Round 1: (challenge * 0x1337) XOR 0xDEADBEEF
 * Round 2: rotate_left(challenge, 5) + 0xCAFEBABE  
 * Round 3: (challenge XOR 0x31337) + complex mixing
 * 
 * Author: CTF Team
 * Version: 1.0
 * ==================================================================
 */

#include "flappy_bird.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ================================================================== */
/* CONFIGURATION CONSTANTS                                            */
/* ================================================================== */

// CTF Server Configuration
#define CTF_SERVER_IP "142.93.103.182"
#define CTF_SERVER_PORT 1337

// Network Protocol Constants
#define MAX_BUFFER_SIZE 256
#define PROTOCOL_ROUNDS 3
#define CHALLENGE_TIMEOUT_MS 5000

// Crypto Constants for Challenge Responses
#define ROUND1_MULTIPLIER 0x1337u
#define ROUND1_XOR_KEY 0xDEADBEEFu
#define ROUND2_ROTATE_BITS 5
#define ROUND2_ADD_CONSTANT 0xCAFEBABEu
#define ROUND3_INITIAL_XOR 0x31337u
#define ROUND3_MIXING_ITERATIONS 16
#define ROUND3_MIXING_CONSTANT 0xA5A5A5A5u

/* ================================================================== */
/* ANTI-DEBUG AND SECURITY FUNCTIONS                                 */
/* ================================================================== */

/**
 * Anti-debugging check using Linux /proc filesystem
 * 
 * This function checks if the current process is being traced by a debugger
 * by reading the TracerPid field from /proc/self/status. If TracerPid is
 * non-zero, it means a debugger is attached.
 * 
 * @return true if no debugger detected, false if debugger is present
 * 
 * Security Note: This is a basic anti-debug measure. Advanced attackers
 * can bypass this, but it raises the bar for casual reverse engineering.
 */
static bool is_debugging_safe(void) {
    FILE* proc_status = fopen("/proc/self/status", "r");
    if (!proc_status) {
        // If we can't read the file, assume it's safe to proceed
        // This handles cases where /proc is not mounted or accessible
        return true;
    }

    char line_buffer[256];
    bool is_safe = true;

    // Search for the TracerPid line in /proc/self/status
    while (fgets(line_buffer, sizeof(line_buffer), proc_status)) {
        if (strncmp(line_buffer, "TracerPid:", 10) == 0) {
            // Extract the PID value after "TracerPid:"
            int tracer_pid = atoi(line_buffer + 10);
            
            // If TracerPid is 0, no debugger is attached
            // If TracerPid is non-zero, a debugger is attached
            is_safe = (tracer_pid == 0);
            break;
        }
    }

    fclose(proc_status);
    return is_safe;
}

/* ================================================================== */
/* NETWORK CONFIGURATION FUNCTIONS                                   */
/* ================================================================== */

/**
 * Retrieve CTF server connection information
 * 
 * This function provides the IP address and port for the CTF server.
 * In this implementation, the server details are hardcoded, but in more
 * advanced versions, this could involve:
 * - Decrypting obfuscated server details
 * - Domain name resolution
 * - Server discovery protocols
 * 
 * @param score Current game score (used for validation)
 * @param bird_x Current bird X coordinate (unused in current implementation)
 * @param bird_y Current bird Y coordinate (unused in current implementation)
 * @param out_ip Output buffer for server IP address (must be at least 16 bytes)
 * @param out_port Output pointer for server port number
 * 
 * Note: The bird position parameters are included for future extensibility
 * and to make static analysis slightly more complex.
 */
static void get_server_connection_info(int score, float bird_x, float bird_y, 
                                     char* out_ip, int* out_port) {
    // Suppress compiler warnings about unused parameters
    // These parameters are kept for future extensibility
    (void)score;
    (void)bird_x; 
    (void)bird_y;
    
    // Set the CTF server connection details
    strncpy(out_ip, CTF_SERVER_IP, 15);
    out_ip[15] = '\0';  // Ensure null termination
    *out_port = CTF_SERVER_PORT;
}

/* ================================================================== */
/* CHALLENGE-RESPONSE CRYPTOGRAPHIC FUNCTIONS                        */
/* ================================================================== */

/**
 * Compute challenge response for the CTF protocol
 * 
 * This function implements the cryptographic challenge-response protocol
 * used by the CTF server. Each round uses a different algorithm to make
 * the challenge progressively more complex.
 * 
 * ALGORITHM DETAILS:
 * 
 * Round 1: Simple multiply and XOR
 * - Multiply challenge by 0x1337 (keeps magical constants theme)
 * - XOR result with 0xDEADBEEF (classic hex-speak constant)
 * 
 * Round 2: Bit rotation and addition
 * - Rotate challenge left by 5 bits (standard crypto operation)
 * - Add 0xCAFEBABE (another hex-speak constant)
 * 
 * Round 3: Complex mixing function
 * - Initial XOR with 0x31337 (leet-speak variant)
 * - 16 iterations of bit mixing operations
 * - Each iteration includes shifts, XORs, and round-dependent constants
 * 
 * @param challenge The challenge number received from server
 * @param round The current protocol round (1, 2, or 3)
 * @return The computed response that should be sent back to server
 * 
 * Security Note: These algorithms are deterministic and reversible,
 * but require knowledge of the specific operations to implement correctly.
 */
static unsigned int compute_challenge_response(unsigned int challenge, int round) {
    unsigned int result = challenge;
    
    switch (round) {
        case 1:
            // Round 1: Multiply by magic constant and XOR
            // This creates a simple but non-obvious transformation
            result = (result * ROUND1_MULTIPLIER) ^ ROUND1_XOR_KEY;
            break;
            
        case 2:
            // Round 2: Bit rotation followed by addition
            // Left rotation by 5 bits is a common cryptographic operation
            result = ((result << ROUND2_ROTATE_BITS) | (result >> (32 - ROUND2_ROTATE_BITS)));
            result += ROUND2_ADD_CONSTANT;
            break;
            
        case 3:
            // Round 3: Complex mixing function
            // This round is intentionally more complex to increase difficulty
            result ^= ROUND3_INITIAL_XOR;
            
            // Perform multiple mixing iterations
            for (int i = 0; i < ROUND3_MIXING_ITERATIONS; i++) {
                // Shift left by 1, XOR with right shift by 31 (rotate-like operation)
                result = (result << 1) ^ (result >> 31);
                
                // XOR with iteration-dependent constant for avalanche effect
                result ^= (unsigned int)(i * ROUND3_MIXING_CONSTANT);
            }
            break;
            
        default:
            // Fallback for unexpected round numbers
            // Simple addition to ensure some transformation occurs
            result += 42u;
            break;
    }
    
    // Ensure result fits in 32 bits (handle potential overflow)
    return result & 0xFFFFFFFFu;
}

/* ================================================================== */
/* NETWORK COMMUNICATION FUNCTIONS                                   */
/* ================================================================== */

/**
 * Main network challenge function - Entry point for CTF protocol
 * 
 * This is the primary function called by the game engine when a player
 * reaches level 5. It handles the complete network challenge workflow:
 * 
 * 1. Validates that the challenge should be triggered (score == 5)
 * 2. Performs anti-debugging checks for security
 * 3. Establishes connection to the CTF server
 * 4. Executes the 3-round challenge-response protocol
 * 5. Displays the final result (flag or failure message)
 * 
 * NETWORK PROTOCOL:
 * - TCP connection to CTF server
 * - Text-based protocol with newline-terminated messages
 * - Server sends challenges in format: "CHALLENGE_N: <number>\n"
 * - Client responds with format: "RESPONSE_N: <computed_value>\n"
 * - After successful authentication, server sends flag
 * 
 * @param score Current game score (must be 5 to trigger challenge)
 * @param bird_x Current bird X coordinate (passed to server info function)
 * @param bird_y Current bird Y coordinate (passed to server info function)
 * @return true if protocol was executed (regardless of success/failure),
 *         false if challenge was not triggered or connection failed
 * 
 * Security Considerations:
 * - Function only activates at specific score to prevent casual discovery
 * - Anti-debugging checks help protect against easy reverse engineering
 * - Network errors are handled gracefully with informative messages
 * - Connection is properly cleaned up in all code paths
 */
bool trigger_network_challenge(int score, float bird_x, float bird_y) {
    /* ============================================================ */
    /* PHASE 1: VALIDATION AND SECURITY CHECKS                     */
    /* ============================================================ */
    
    // Only trigger the challenge when player reaches exactly level 5
    // This prevents accidental activation and adds to the discovery challenge
    if (score != 5) {
        return false;  // Quietly return without logging for stealth
    }
    
    printf("[CTF] Player reached level 5! Initiating network challenge...\n");
    
    // Perform anti-debugging check to increase reverse engineering difficulty
    if (!is_debugging_safe()) {
        printf("[CTF] Security check failed - aborting challenge\n");
        printf("[CTF] Hint: Try running without debugging tools\n");
        return false;
    }
    
    printf("[CTF] Security checks passed\n");
    
    /* ============================================================ */
    /* PHASE 2: NETWORK CONNECTION SETUP                           */
    /* ============================================================ */
    
    // Get server connection information
    char server_ip[16] = {0};  // IPv4 address string buffer
    int server_port = 0;
    get_server_connection_info(score, bird_x, bird_y, server_ip, &server_port);
    
    printf("[CTF] Connecting to challenge server: %s:%d\n", server_ip, server_port);
    
    // Create TCP socket for communication with CTF server
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) {
        perror("[CTF] Failed to create socket");
        return false;
    }
    
    // Configure server address structure
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((uint16_t)server_port);
    
    // Convert IP address string to binary representation
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        printf("[CTF] Invalid server IP address: %s\n", server_ip);
        close(socket_fd);
        return false;
    }
    
    // Establish connection to the CTF server
    if (connect(socket_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("[CTF] Failed to connect to challenge server");
        printf("[CTF] Make sure the server is running and accessible\n");
        close(socket_fd);
        return false;
    }
    
    printf("[CTF] Successfully connected to challenge server!\n");
    
    /* ============================================================ */
    /* PHASE 3: CHALLENGE-RESPONSE PROTOCOL EXECUTION              */
    /* ============================================================ */
    
    char protocol_buffer[MAX_BUFFER_SIZE];
    
    // Execute the 3-round challenge-response protocol
    for (int current_round = 1; current_round <= PROTOCOL_ROUNDS; current_round++) {
        printf("[CTF] --- Round %d ---\n", current_round);
        
        /* -------------------- RECEIVE CHALLENGE -------------------- */
        
        // Receive challenge from server
        ssize_t bytes_received = recv(socket_fd, protocol_buffer, sizeof(protocol_buffer) - 1, 0);
        
        if (bytes_received <= 0) {
            printf("[CTF] ERROR: Failed to receive challenge for round %d\n", current_round);
            close(socket_fd);
            return false;
        }
        
        // Null-terminate the received data for string processing
        protocol_buffer[bytes_received] = '\0';
        
        printf("[CTF] Received challenge: %s", protocol_buffer);  // Note: challenge includes newline
        
        /* -------------------- PARSE CHALLENGE -------------------- */
        
        unsigned int challenge_value = 0;
        
        // Parse challenge using expected format: "CHALLENGE_N: <number>\n"
        // The %*d skips the round number since we track it separately
        int parse_result = sscanf(protocol_buffer, "CHALLENGE_%*d: %u", &challenge_value);
        
        if (parse_result != 1) {
            printf("[CTF] ERROR: Invalid challenge format received\n");
            printf("[CTF] Expected: 'CHALLENGE_N: <number>', got: %s", protocol_buffer);
            close(socket_fd);
            return false;
        }
        
        printf("[CTF] Parsed challenge value: %u\n", challenge_value);
        
        /* -------------------- COMPUTE RESPONSE -------------------- */
        
        // Compute the response using the appropriate algorithm for this round
        unsigned int response_value = compute_challenge_response(challenge_value, current_round);
        
        printf("[CTF] Computed response: %u\n", response_value);
        
        /* -------------------- SEND RESPONSE -------------------- */
        
        // Format response message for transmission
        int message_length = snprintf(protocol_buffer, sizeof(protocol_buffer), 
                                    "RESPONSE_%d: %u\n", current_round, response_value);
        
        if (message_length >= (int)sizeof(protocol_buffer)) {
            printf("[CTF] ERROR: Response message too long\n");
            close(socket_fd);
            return false;
        }
        
        // Send response to server
        ssize_t bytes_sent = send(socket_fd, protocol_buffer, (size_t)message_length, 0);
        
        if (bytes_sent != message_length) {
            printf("[CTF] ERROR: Failed to send complete response\n");
            close(socket_fd);
            return false;
        }
        
        printf("[CTF] Sent response: %s", protocol_buffer);  // Note: response includes newline
    }
    
    /* ============================================================ */
    /* PHASE 4: RECEIVE FINAL RESULT                               */
    /* ============================================================ */
    
    printf("[CTF] All rounds completed! Waiting for final result...\n");
    
    // Receive the final result from server (flag or failure message)
    ssize_t final_bytes = recv(socket_fd, protocol_buffer, sizeof(protocol_buffer) - 1, 0);
    
    if (final_bytes > 0) {
        protocol_buffer[final_bytes] = '\0';
        
        printf("\n");
        printf("================================================================\n");
        printf("                    CHALLENGE RESULT                           \n"); 
        printf("================================================================\n");
        printf("%s\n", protocol_buffer);
        printf("================================================================\n");
        
        // Check if we received a flag (success indicator)
        if (strstr(protocol_buffer, "VOIDB0X{") != NULL || strstr(protocol_buffer, "SUCCESS") != NULL) {
            printf("\n🎉 CONGRATULATIONS! You have successfully completed the CTF challenge! 🎉\n");
        }
    } else {
        printf("[CTF] WARNING: No final response received from server\n");
        printf("[CTF] The challenge protocol may have been interrupted\n");
    }
    
    /* ============================================================ */
    /* PHASE 5: CLEANUP AND COMPLETION                             */
    /* ============================================================ */
    
    // Close the socket connection
    close(socket_fd);
    printf("[CTF] Network challenge completed - connection closed\n");
    
    return true;  // Protocol was executed successfully
}
