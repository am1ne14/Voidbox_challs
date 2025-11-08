/*
 * network.c
 * Clean, well-documented network challenge module for the Flappy Bird CTF.
 * When triggered with exact score 31337 it connects to a challenge server,
 * performs a 3-round challenge-response protocol and prints the returned flag.
 * Keep this module self-contained and easy to read for maintainability.
 */

#include "flappy_bird.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// Standard socket includes are available through the header (flappy_bird.h)

// Obfuscated server data (IP and port) - simple XOR with 0x33 to avoid cleartext in the binary.
// For clarity in this implementation the encoded bytes represent "127.0.0.1" and port 1337
// after decoding with the runtime key.
static unsigned char server_data[] = {
    /* encoded "127.0.0.1" bytes */ 0x7E, 0x5E, 0x67, 0x4E, 0x5E, 0x67, 0x4E, 0x00,
    /* encoded port (network-order 2 bytes) */ 0x44, 0x65
};

// Anti-debug: return true if we are NOT being traced
static bool check_debug_environment(void) {
    FILE* f = fopen("/proc/self/status", "r");
    if (!f) return true; // Can't check -> allow

    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "TracerPid:", 10) == 0) {
            int pid = atoi(line + 10);
            fclose(f);
            return pid == 0;
        }
    }

    fclose(f);
    return true;
}

// Decode server IP and port using a simple runtime key derived from game state.
// This ties the decoding to the in-game state, making static decoding slightly harder
// while keeping the implementation readable.
static void decode_server_info(int score, float bird_x, float bird_y, char* out_ip, int* out_port) {
    unsigned char key = (unsigned char)((score & 0xFF) ^ ((int)bird_x & 0xFF) ^ ((int)bird_y & 0xFF) ^ 0x33);

    // Decode IP bytes (first 8 entries)
    for (int i = 0; i < 8; ++i) {
        unsigned char b = server_data[i] ^ key;
        out_ip[i] = (char)b;
        if (b == 0) { // zero terminator in case
            out_ip[i] = '\0';
            break;
        }
    }
    out_ip[8] = '\0';

    // Decode port (stored in network-order high, low)
    unsigned char p_hi = server_data[8] ^ key;
    unsigned char p_lo = server_data[9] ^ key;
    int port = ((int)p_hi << 8) | (int)p_lo;

    // Sanity-check: if decoded port looks invalid, use 1337 as fallback
    if (port < 1024 || port > 65535) port = 1337;
    *out_port = port;
}

// Compute expected response for each challenge round. The math is intentionally
// non-trivial but deterministic; keeping it here makes it easy to read and test.
static unsigned int compute_response(unsigned int challenge, int round) {
    unsigned int r = challenge;
    switch (round) {
        case 1:
            r = (r * 0x1337u) ^ 0xDEADBEEFu;
            break;
        case 2: {
            // rotate left 5 then add constant
            r = ((r << 5) | (r >> (32 - 5)));
            r += 0xCAFEBABEu;
            break;
        }
        case 3: {
            r ^= 0x31337u;
            // a few simple mixing steps
            for (int i = 0; i < 16; ++i) {
                r = (r << 1) ^ (r >> 31);
                r ^= (unsigned int)(i * 0xA5A5A5A5u);
            }
            break;
        }
        default:
            r += 42u;
            break;
    }
    return r;
}

// Public: trigger_network_challenge
// Connects to the challenge server and performs 3 rounds of challenge-response.
// Returns true if the whole protocol was executed (success/failure); the actual
// success is printed to stdout (flag or failure message).
bool trigger_network_challenge(int score, float bird_x, float bird_y) {
    // Only run on exact score match
    if (score != 31337) return false;

    // Anti-debug check
    if (!check_debug_environment()) {
        printf("[network] Debugger detected; aborting network challenge.\n");
        return false;
    }

    char server_ip[16] = {0};
    int server_port = 0;
    decode_server_info(score, bird_x, bird_y, server_ip, &server_port);

    printf("[network] Connecting to %s:%d\n", server_ip[0] ? server_ip : "127.0.0.1", server_port);

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("socket");
        return false;
    }

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)server_port);
    if (server_ip[0]) {
        inet_pton(AF_INET, server_ip, &addr.sin_addr);
    } else {
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    }

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("connect");
        close(sock);
        return false;
    }

    char buf[256];
    for (int round = 1; round <= 3; ++round) {
        // receive challenge line
        ssize_t n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            printf("[network] Failed to receive challenge for round %d\n", round);
            close(sock);
            return false;
        }
        buf[n] = '\0';
        unsigned int challenge = 0;
        // Expected server format: "CHALLENGE_<round>: <number>\n"
        if (sscanf(buf, "CHALLENGE_%*d: %u", &challenge) != 1) {
            printf("[network] Unexpected challenge format: %s\n", buf);
            close(sock);
            return false;
        }

        unsigned int response = compute_response(challenge, round);
        snprintf(buf, sizeof(buf), "RESPONSE_%d: %u\n", round, response);
        send(sock, buf, strlen(buf), 0);
    }

    // Receive final result (flag or failure)
    ssize_t m = recv(sock, buf, sizeof(buf) - 1, 0);
    if (m > 0) {
        buf[m] = '\0';
        printf("[network] Server response:\n%s\n", buf);
    } else {
        printf("[network] No final response from server\n");
    }

    close(sock);
    return true;
}
