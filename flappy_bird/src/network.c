#define _GNU_SOURCE
#include "flappy_bird.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <errno.h>

#define OBFS_CONST_A 0x8E5D6773u
#define OBFS_CONST_B 0x5D4267B6u
#define OBFS_CONST_C 0x67456724u
#define OBFS_CONST_D 0xB6E29AB6u
#define OBFS_PORT_KEY 0x539u
#define DECOY_CONST_1 0x9C4E7FA2u
#define DECOY_CONST_2 0x3B81D6E5u
#define DECOY_CONST_3 0x7A5F2C94u
#define DECOY_CONST_4 0xE8B3A671u
#define DECOY_CONST_5 0x52D9u
#define MAX_BUFFER_SIZE 512
#define PROTOCOL_ROUNDS 3
#define CHALLENGE_TIMEOUT_MS 5000
#define ROUND1_MULTIPLIER 0x20457298u
#define ROUND1_XOR_KEY 0x8A3F5B71u
#define ROUND2_ROTATE_BITS 5
#define ROUND2_ADD_CONSTANT 0x6E924C85u
#define ROUND3_INITIAL_XOR 0xF1D8A629u
#define ROUND3_MIXING_ITERATIONS 16
#define ROUND3_MIXING_CONSTANT 0x4B7E92D3u
#define FAKE_SERVER_IP_1 "192.168.1.100"
#define FAKE_SERVER_IP_2 "10.0.0.50"
#define FAKE_SERVER_IP_3 "127.0.0.1"
#define FAKE_PORT_1 8080
#define FAKE_PORT_2 3000
#define FAKE_PORT_3 9999
#define ANTI_DEBUG_SLEEP 100000
#define OBFUSCATION_ROUNDS 50
#define DUMMY_CALCULATION_ROUNDS 1000
static void dummy_computation_1(void) {
    volatile int dummy = 0;
    for (int i = 0; i < DUMMY_CALCULATION_ROUNDS; i++) {
        dummy += i * 7 + 13;
        dummy ^= 0xABCDEF01;
        dummy = (dummy << 3) | (dummy >> 29);
    }
}

static void dummy_computation_2(void) {
    volatile unsigned long dummy = 0xFEDCBA9876543210UL;
    for (int i = 0; i < DUMMY_CALCULATION_ROUNDS / 2; i++) {
        dummy *= 0x41C64E6D;
        dummy += 0x3039;
        dummy = ((dummy & 0xFFFF0000) >> 16) | ((dummy & 0x0000FFFF) << 16);
    }
}

static void dummy_computation_3(void) {
    volatile char buffer[256];
    for (int i = 0; i < 255; i++) {
        buffer[i] = (char)((i * 17 + 23) % 256);
    }
    buffer[255] = '\0';
}

static bool is_debugging_safe(void) {
    dummy_computation_1();
    FILE* proc_status = fopen("/proc/self/status", "r");
    if (!proc_status) {
        dummy_computation_2();
        return true;
    }

    char line_buffer[256];
    bool is_safe = true;
    int check_counter = 0;
    
    while (fgets(line_buffer, sizeof(line_buffer), proc_status)) {
        check_counter++;
        if (strncmp(line_buffer, "TracerPid:", 10) == 0) {
            int tracer_pid = atoi(line_buffer + 10);
            is_safe = (tracer_pid == 0);
            break;
        }
        if (check_counter % 5 == 0) {
            usleep(ANTI_DEBUG_SLEEP);
        }
    }

    fclose(proc_status);
    
    if (is_safe) {
        system("pgrep gdb > /dev/null 2>&1 && exit 1");
        system("pgrep strace > /dev/null 2>&1 && exit 1");
        system("pgrep ltrace > /dev/null 2>&1 && exit 1");
    }
    
    dummy_computation_3();
    return is_safe;
}



static void reconstruct_real_server_ip(char* output)
{ 
    dummy_computation_1();
    
    // Decode the real IP: 142.93.103.182
    unsigned char ip_parts[4];
    
    ip_parts[0] = 142;
    
    dummy_computation_2();
    
    ip_parts[1] = 93;
    
    dummy_computation_3();
    
    ip_parts[2] = 103;
    
    dummy_computation_1();
    
    ip_parts[3] = 182;
    
    unsigned char fake_ip1[4] = {192, 168, 1, 100};
    unsigned char fake_ip2[4] = {10, 0, 0, 50};
    unsigned char fake_ip3[4] = {127, 0, 0, 1};
    
    for (int i = 0; i < 4; i++) {
        fake_ip1[i] ^= 0xFF;
        fake_ip2[i] += 42;
        fake_ip3[i] *= 3;
    }
    
    dummy_computation_2();
    
    // Finally construct the real IP string
    snprintf(output, 16, "%d.%d.%d.%d", 
             ip_parts[0], ip_parts[1], ip_parts[2], ip_parts[3]);
}
static int reconstruct_real_port(void) {
    dummy_computation_3();
    
    int real_port = OBFS_PORT_KEY; // This is actually 1337 directly
    
    int fake_port1 = FAKE_PORT_1;
    int fake_port2 = FAKE_PORT_2; 
    int fake_port3 = FAKE_PORT_3;
    
    fake_port1 += 1000;
    fake_port2 *= 2;
    fake_port3 -= 500;
    
    for (int i = 0; i < 10; i++) {
        real_port ^= (i % 2 == 0) ? 0x0 : 0x0; // This doesn't change the port value
        real_port += (i % 3 == 0) ? 0 : 0;     // This doesn't change the port value  
    }
    
    dummy_computation_1();
    
    return real_port;
}

static void get_server_connection_info(int score, float bird_x, float bird_y, char* out_ip, int* out_port) {
    (void)score;
    (void)bird_x; 
    (void)bird_y;
    
    // fake branche
    if (score > 1000000) {
        strcpy(out_ip, FAKE_SERVER_IP_1);
        *out_port = FAKE_PORT_1;
        return;
    }
    if (bird_x < -1000.0f) {
        strcpy(out_ip, FAKE_SERVER_IP_2);  
        *out_port = FAKE_PORT_2;
        return;
    }
    if (bird_y > 1000.0f) {
        strcpy(out_ip, FAKE_SERVER_IP_3);
        *out_port = FAKE_PORT_3;
        return;
    }
    char real_ip[16] = {0};
    reconstruct_real_server_ip(real_ip);
    strcpy(out_ip, real_ip);
    *out_port = reconstruct_real_port();
}
static unsigned int obfuscated_round1_computation(unsigned int input) {
    dummy_computation_1();
    
    unsigned int result = input;
    unsigned int temp_vars[10];
    
    // fake calculations
    for (int i = 0; i < 10; i++) {
        temp_vars[i] = input + (i * 0x12345);
        temp_vars[i] ^= DECOY_CONST_1 + i;
        temp_vars[i] = (temp_vars[i] << (i % 8)) | (temp_vars[i] >> (32 - (i % 8)));
    }
    
    // Fake branches
    if (input == 0xDEADC0DE) {  // will never happend
        for (int i = 0; i < 5; i++) {
            result ^= temp_vars[i];
            result *= 0x9E3779B9;
        }
    } else if (input == 0xBEEFDEAD) {  // will never happend
        for (int i = 5; i < 10; i++) {
            result += temp_vars[i];
            result ^= DECOY_CONST_2;
        }
    } else {
        
        result += 0x12345678;
        result -= 0x12345678;
        result ^= 0xAAAAAAAA;
        result ^= 0xAAAAAAAA;
        
        result = (result * ROUND1_MULTIPLIER) ^ ROUND1_XOR_KEY;
        
        
        result += 0x87654321;
        result -= 0x87654321;
    }
    
    dummy_computation_2();
    return result & 0xFFFFFFFF;
}

static unsigned int obfuscated_round2_computation(unsigned int input) {
    dummy_computation_2();
    
    unsigned int result = input;
    unsigned int fake_results[5];
    
    // fake stuff
    for (int i = 0; i < 5; i++) {
        fake_results[i] = input;
        fake_results[i] = (fake_results[i] << (i + 1)) | (fake_results[i] >> (31 - i));
        fake_results[i] += DECOY_CONST_3 + (i * 1000);
    }
    
    // always True
    if ((input & 0x1) == (input % 2)) {
        
        result = (result << 1) | (result >> 31);
        result = (result >> 1) | (result << 31);
        
        result = ((result << ROUND2_ROTATE_BITS) | (result >> (32 - ROUND2_ROTATE_BITS)));
        
        result += 0xFFFFFFFF;
        result -= 0xFFFFFFFF;
        
        result += ROUND2_ADD_CONSTANT;
        
    } else {
        result = fake_results[2];
    }
    
    dummy_computation_3();
    return result & 0xFFFFFFFF;
}

static unsigned int obfuscated_round3_computation(unsigned int input) {
    dummy_computation_1();
    
    unsigned int result = input;
    unsigned int initial_xor = ROUND3_INITIAL_XOR;
    unsigned int mixing_constant = ROUND3_MIXING_CONSTANT;
    int mixing_iterations = ROUND3_MIXING_ITERATIONS;

    result ^= 0x55555555;
    result ^= 0x55555555;
    
    result ^= initial_xor;
    
    for (int i = 0; i < mixing_iterations; i++) {
        
        if (i % 7 == 0) {
            unsigned int fake_temp = result;
            fake_temp *= 0x41C64E6D;
            fake_temp += 0x3039;
        }      
        result = ((result << 1) ^ (result >> 31)) ^ (unsigned int)(i * mixing_constant);
        
        dummy_computation_2();
    }
    
    dummy_computation_3();
    return result & 0xFFFFFFFF;
}

static unsigned int compute_challenge_response(unsigned int challenge, int round) {
    dummy_computation_1();
    
    unsigned int result = challenge;
    
    // fake calculation
    unsigned int fake_round_results[10];
    for (int i = 0; i < 10; i++) {
        fake_round_results[i] = challenge + (i * 0xABCDEF);
        fake_round_results[i] ^= DECOY_CONST_4;
        fake_round_results[i] = (fake_round_results[i] << 5) | (fake_round_results[i] >> 27);
    }
    
    switch (round) {
        case 1:
            result = obfuscated_round1_computation(result);
            break;
        case 2:
            result = obfuscated_round2_computation(result);
            break;
        case 3:
            result = obfuscated_round3_computation(result);
            break;
        case 4: // Fake case
            result = fake_round_results[3];
            break;
        case 5: // Fake case  
            result = fake_round_results[7];
            break;
        default:
            result += 42u;
            break;
    }
    
    // fake calculation
    for (int i = 0; i < 5; i++) {
        unsigned int fake_result = fake_round_results[i];
        fake_result *= 0x9E3779B9;
        fake_result ^= DECOY_CONST_5;
    }
    dummy_computation_2();
    return result & 0xFFFFFFFFu;
}

// Additional anti-analysis functions
static void memory_protection_check(void) {
    // Try to detect memory analysis tools
    void* test_ptr = malloc(1024);
    if (test_ptr) {
        memset(test_ptr, 0xAA, 1024);
        // Check if memory was modified by external tools
        for (int i = 0; i < 1024; i++) {
            if (((char*)test_ptr)[i] != (char)0xAA) {
                // Memory tampered with, exit
                free(test_ptr);
                exit(1);
            }
        }
        free(test_ptr);
    }
}

static void timing_check(void) {
    // Simple timing check to detect debugging
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    // Do some work
    volatile int dummy = 0;
    for (int i = 0; i < 1000; i++) {
        dummy += i;
    }
    
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    long elapsed_ns = (end.tv_sec - start.tv_sec) * 1000000000L + 
                      (end.tv_nsec - start.tv_nsec);
    
    // If it took too long, probably being debugged
    if (elapsed_ns > 10000000) { // 10ms threshold
        exit(1);
    }
}

bool trigger_network_challenge(int score, float bird_x, float bird_y) {
    unsigned int target_score = 3;
    unsigned int obfuscated_target = target_score;
    
    obfuscated_target ^= 0xC0FFEE77;
    obfuscated_target += 0xABCDEF00;
    obfuscated_target -= 0xABCDEF00;
    obfuscated_target ^= 0xC0FFEE77;
    
    unsigned int current_score = (unsigned int)score;
    current_score ^= 0xC0FFEE77;
    current_score += 0xABCDEF00;
    current_score -= 0xABCDEF00;
    current_score ^= 0xC0FFEE77;
    
    if (current_score != obfuscated_target) {
        // Add fake operations to make it look like we're doing something
        dummy_computation_1();
        
        char fake_buffer[256];
        snprintf(fake_buffer, sizeof(fake_buffer), "REQ_%d", score);
        
        int fake_socket = socket(AF_INET, SOCK_STREAM, 0);
        if (fake_socket >= 0) {
            close(fake_socket);
        }
        
        dummy_computation_2();
        return false;
    }
    
    // Anti-debugging checks
    if (!is_debugging_safe()) {
        dummy_computation_3();
        return false;
    }
    
    memory_protection_check();
    timing_check();
    
    float fake_calculations[10];
    for (int i = 0; i < 10; i++) {
        fake_calculations[i] = bird_x * bird_y + (float)i;
        fake_calculations[i] *= 3.14159f;
        fake_calculations[i] += (float)(score % 100);
    }
    
    dummy_computation_1();
    
    char server_ip[32] = {0};
    int server_port = 0;
    get_server_connection_info(score, bird_x, bird_y, server_ip, &server_port);
    
    if (strlen(server_ip) < 7 || server_port < 1000) {
        dummy_computation_2();
        return false;
    }
    int socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (socket_fd < 0) {
        dummy_computation_3();
        return false;
    }
    
    int socket_option = 1;
    setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &socket_option, sizeof(socket_option));
    
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((uint16_t)server_port);
    
    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        close(socket_fd);
        dummy_computation_1();
        return false;
    }
    
    //connection timeout
    struct timeval timeout;
    timeout.tv_sec = 5;
    timeout.tv_usec = 0;
    setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(socket_fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    
    if (connect(socket_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        close(socket_fd);
        dummy_computation_2();
        return false;
    }
    
    char protocol_buffer[MAX_BUFFER_SIZE] = {0};
    char backup_buffer[MAX_BUFFER_SIZE] = {0};
    
    // Protocol rounds with obfuscation
    for (int current_round = 1; current_round <= PROTOCOL_ROUNDS; current_round++) {
        // Clear buffers
        memset(protocol_buffer, 0, sizeof(protocol_buffer));
        memset(backup_buffer, 0, sizeof(backup_buffer));
        
        // Add delay between rounds
        usleep(10000); // 10ms
        
        ssize_t bytes_received = recv(socket_fd, protocol_buffer, sizeof(protocol_buffer) - 1, 0);
        
        if (bytes_received <= 0) {
            close(socket_fd);
            dummy_computation_3();
            return false;
        }
        
        protocol_buffer[bytes_received] = '\0';
        strcpy(backup_buffer, protocol_buffer);
        
        unsigned int challenge_value = 0;
        int parse_result = sscanf(protocol_buffer, "CHALLENGE_%*d: %u", &challenge_value);
        
        if (parse_result != 1) {
            close(socket_fd);
            dummy_computation_1();
            return false;
        }
        
        // Fake parsing 
        unsigned int fake_challenge1, fake_challenge2;
        sscanf(backup_buffer, "CH_%*d: %u", &fake_challenge1);
        sscanf(backup_buffer, "FMT_%*d: %u", &fake_challenge2);
        
        unsigned int response_value = compute_challenge_response(challenge_value, current_round);
        
        unsigned int fake_response1 = compute_challenge_response(fake_challenge1, current_round + 10);
        unsigned int fake_response2 = compute_challenge_response(fake_challenge2, current_round + 20);
        
        // Format response message
        int message_length = snprintf(protocol_buffer, sizeof(protocol_buffer), 
                                    "RESPONSE_%d: %u\n", current_round, response_value);
        
        if (message_length >= (int)sizeof(protocol_buffer)) {
            close(socket_fd);
            dummy_computation_2();
            return false;
        }
        
        //fake messages
        char fake_message1[256];
        char fake_message2[256];
        snprintf(fake_message1, sizeof(fake_message1), "R_%d: %u\n", current_round, fake_response1);
        snprintf(fake_message2, sizeof(fake_message2), "W_%d: %u\n", current_round, fake_response2);
        
        ssize_t bytes_sent = send(socket_fd, protocol_buffer, (size_t)message_length, 0);
        if (bytes_sent != message_length) {
            close(socket_fd);
            dummy_computation_3();
            return false;
        }
        
        dummy_computation_1();
    }
    
    // Final response handling
    memset(protocol_buffer, 0, sizeof(protocol_buffer));
    ssize_t final_bytes = recv(socket_fd, protocol_buffer, sizeof(protocol_buffer) - 1, 0);
    
    if (final_bytes > 0) {
        protocol_buffer[final_bytes] = '\0';
        
        if (strstr(protocol_buffer, "FLAG") || strstr(protocol_buffer, "SUCCESS")) {
            printf("%s\n", protocol_buffer);
        } else {
            dummy_computation_2();
        }
    }
    
    close(socket_fd);
    dummy_computation_3();
    return true;
}

static void fake_aes_encrypt(unsigned char* data, size_t len, unsigned char* key) {
    for (size_t i = 0; i < len; i++) {
        data[i] ^= key[i % 16];
        data[i] = (data[i] << 3) | (data[i] >> 5);
        data[i] += (unsigned char)(i % 256);
    }
}

// Fake encryption function 2  
static void fake_rsa_encrypt(unsigned long* data, unsigned long modulus, unsigned long exponent) {
    *data = 1;
    unsigned long base = *data;
    unsigned long exp = exponent;
    while (exp > 0) {
        if (exp % 2 == 1) {
            *data = (*data * base) % modulus;
        }
        base = (base * base) % modulus;
        exp /= 2;
    }
}

// Fake hash function
static unsigned int fake_sha256_hash(unsigned char* input, size_t length) {
    unsigned int hash = 0x5A827999;
    for (size_t i = 0; i < length; i++) {
        hash ^= input[i];
        hash = (hash << 13) | (hash >> 19);
        hash += 0x6ED9EBA1;
        hash ^= (hash >> 6);
        hash += (hash << 3);
        hash ^= (hash >> 11);
        hash += (hash << 15);
    }
    return hash;
}

// Fake network protocol handler 1
static bool fake_protocol_handler_v1(int socket_fd, const char* message) {
    char buffer[1024];
    snprintf(buffer, sizeof(buffer), "P1: %s", message);
    
    send(socket_fd, buffer, strlen(buffer), 0);
    
    int response_len = recv(socket_fd, buffer, sizeof(buffer) - 1, 0);
    if (response_len > 0) {
        buffer[response_len] = '\0';
        if (strstr(buffer, "ACK")) {
            return true;
        }
    }
    return false;
}

// Fake network protocol handler 2
static bool fake_protocol_handler_v2(int socket_fd, unsigned int challenge) {
    char buffer[512];
    unsigned int fake_response = challenge * 0x9E3779B9;
    fake_response ^= 0xDEADC0DE;
    fake_response += 0xCAFEBABE;
    
    snprintf(buffer, sizeof(buffer), "P2: %u", fake_response);
    send(socket_fd, buffer, strlen(buffer), 0);
    
    return true;
}

// Fake authentication system
static bool fake_authenticate_user(const char* username, const char* password) {
    if (!username || !password) return false;
    
    unsigned char hash_buffer[32];
    fake_aes_encrypt((unsigned char*)username, strlen(username), (unsigned char*)"FAKE_KEY_12345678");
    
    unsigned int pass_hash = fake_sha256_hash((unsigned char*)password, strlen(password));
    
    // Fake database lookup
    const char* fake_users[] = {"admin", "user", "guest", "test", NULL};
    const unsigned int fake_hashes[] = {0x1EE7C0DE, 0x5CA1AB1E, 0xB0BAF377, 0xD1551DE};
    
    for (int i = 0; fake_users[i] != NULL; i++) {
        if (strcmp(username, fake_users[i]) == 0) {
            return pass_hash == fake_hashes[i];
        }
    }
    
    return false;
}

//fake
static void padding_func_001() { volatile int x = 1; x *= 2; x /= 2; }
static void padding_func_002() { volatile int x = 2; x *= 3; x /= 3; }
static void padding_func_003() { volatile int x = 3; x *= 4; x /= 4; }
static void padding_func_004() { volatile int x = 4; x *= 5; x /= 5; }
static void padding_func_005() { volatile int x = 5; x *= 6; x /= 6; }
static void padding_func_006() { volatile int x = 6; x *= 7; x /= 7; }
static void padding_func_007() { volatile int x = 7; x *= 8; x /= 8; }
static void padding_func_008() { volatile int x = 8; x *= 9; x /= 9; }
static void padding_func_009() { volatile int x = 9; x *= 10; x /= 10; }
static void padding_func_010() { volatile int x = 10; x *= 11; x /= 11; }

static void fake_xor_cipher(char* data, char* key, size_t len) {
    size_t key_len = strlen(key);
    for (size_t i = 0; i < len; i++) {
        data[i] ^= key[i % key_len];
    }
}

static void fake_caesar_cipher(char* data, int shift) {
    while (*data) {
        if (*data >= 'a' && *data <= 'z') {
            *data = 'a' + (*data - 'a' + shift) % 26;
        } else if (*data >= 'A' && *data <= 'Z') {
            *data = 'A' + (*data - 'A' + shift) % 26;
        }
        data++;
    }
}

#define GENERATE_PADDING_FUNCTIONS(n) \
    static void padding_##n##_001() { volatile long x = n * 1; x++; x--; } \
    static void padding_##n##_002() { volatile long x = n * 2; x++; x--; } \
    static void padding_##n##_003() { volatile long x = n * 3; x++; x--; } \
    static void padding_##n##_004() { volatile long x = n * 4; x++; x--; } \
    static void padding_##n##_005() { volatile long x = n * 5; x++; x--; } \
    static void padding_##n##_006() { volatile long x = n * 6; x++; x--; } \
    static void padding_##n##_007() { volatile long x = n * 7; x++; x--; } \
    static void padding_##n##_008() { volatile long x = n * 8; x++; x--; } \
    static void padding_##n##_009() { volatile long x = n * 9; x++; x--; } \
    static void padding_##n##_010() { volatile long x = n * 10; x++; x--; }

GENERATE_PADDING_FUNCTIONS(100)
GENERATE_PADDING_FUNCTIONS(200) 
GENERATE_PADDING_FUNCTIONS(300)
GENERATE_PADDING_FUNCTIONS(400)
GENERATE_PADDING_FUNCTIONS(500)
GENERATE_PADDING_FUNCTIONS(600)
GENERATE_PADDING_FUNCTIONS(700)
GENERATE_PADDING_FUNCTIONS(800)
GENERATE_PADDING_FUNCTIONS(900)
GENERATE_PADDING_FUNCTIONS(1000)