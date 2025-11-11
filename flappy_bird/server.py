#!/usr/bin/env python3
"""
==================================================================
FLAPPY BIRD CTF - CHALLENGE SERVER
==================================================================

This server implements the network challenge component for the Flappy Bird CTF.
When players reach level 5, their game clients connect to this server to
complete a cryptographic challenge-response protocol.

PROTOCOL OVERVIEW:
1. Client connects via TCP to port 1337
2. Server sends 3 sequential challenges
3. Client must compute correct responses using specific algorithms
4. Server validates responses and sends flag if all are correct

CHALLENGE ALGORITHMS:
- Round 1: (challenge * 0x1337) XOR 0xDEADBEEF
- Round 2: rotate_left(challenge, 5) + 0xCAFEBABE
- Round 3: (challenge XOR 0x31337) + complex mixing operations

SECURITY FEATURES:
- Multi-round authentication prevents simple replay attacks
- Different algorithms per round increase complexity
- Randomized challenges prevent pre-computation
- Detailed logging for monitoring and forensics

DEPLOYMENT:
- Run on VPS with public IP address
- Ensure port 1337 is open in firewall
- Monitor logs for connection attempts and success/failure rates

Author: CTF Team
Version: 1.0
==================================================================
"""

import socket
import threading
import time
import random
import struct
import sys
import signal
from datetime import datetime

# ================================================================
# CONFIGURATION CONSTANTS  
# ================================================================

# Server configuration
DEFAULT_HOST = '0.0.0.0'          # Listen on all interfaces
DEFAULT_PORT = 1337                # CTF challenge port
MAX_CONNECTIONS = 50               # Maximum concurrent connections
CONNECTION_TIMEOUT = 60            # Timeout for client connections (seconds)

# Protocol configuration
PROTOCOL_ROUNDS = 3                # Number of challenge-response rounds
BUFFER_SIZE = 1024                # Network buffer size

# Challenge algorithm constants (must match client implementation)
ROUND1_MULTIPLIER = 0x1337
ROUND1_XOR_KEY = 0xDEADBEEF
ROUND2_ROTATE_BITS = 5
ROUND2_ADD_CONSTANT = 0xCAFEBABE
ROUND3_INITIAL_XOR = 0x31337
ROUND3_MIXING_ITERATIONS = 16
ROUND3_MIXING_CONSTANT = 0xA5A5A5A5

# CTF flag (customize this for your CTF)
CTF_FLAG = "VOIDB0X{fl4ppy_m4st3r_l3v3l_5_4ch13v3d}"

# ================================================================
# MAIN SERVER CLASS
# ================================================================

class FlappyBirdCTFServer:
    """
    Main CTF server class implementing the challenge-response protocol
    """
    
    def __init__(self, host=DEFAULT_HOST, port=DEFAULT_PORT):
        """Initialize the CTF server"""
        self.host = host
        self.port = port
        self.flag = CTF_FLAG
        self.running = True
        self.total_connections = 0
        self.successful_challenges = 0
        
    def _timestamp(self):
        """Get current timestamp string for logging"""
        return datetime.now().strftime("%H:%M:%S")
        
    def _log(self, message, client_addr=None):
        """Log message with timestamp and optional client info"""
        if client_addr:
            print(f"[{self._timestamp()}] {message} (client: {client_addr[0]}:{client_addr[1]})")
        else:
            print(f"[{self._timestamp()}] {message}")
            
    def compute_expected_response(self, challenge, round_num):
        """
        Compute the expected response for a given challenge and round
        
        This function implements the same algorithms as the client to validate responses.
        
        Args:
            challenge (int): The challenge number sent to client
            round_num (int): Current round number (1, 2, or 3)
            
        Returns:
            int: The expected response value
        """
        # Ensure challenge fits in 32 bits
        r = challenge & 0xFFFFFFFF
        
        if round_num == 1:
            # Round 1: Multiply by magic constant, then XOR
            r = ((r * ROUND1_MULTIPLIER) ^ ROUND1_XOR_KEY) & 0xFFFFFFFF
            
        elif round_num == 2:
            # Round 2: Rotate left by 5 bits, then add constant
            r = (((r << ROUND2_ROTATE_BITS) | (r >> (32 - ROUND2_ROTATE_BITS))) + ROUND2_ADD_CONSTANT) & 0xFFFFFFFF
            
        elif round_num == 3:
            # Round 3: Complex mixing function
            r ^= ROUND3_INITIAL_XOR
            
            # Perform mixing iterations
            for i in range(ROUND3_MIXING_ITERATIONS):
                r = (((r << 1) ^ (r >> 31)) ^ (i * ROUND3_MIXING_CONSTANT)) & 0xFFFFFFFF
                
        else:
            # Fallback for unexpected round numbers
            r = (r + 42) & 0xFFFFFFFF
            
        return r
    
    def handle_client(self, client_socket, client_address):
        """
        Handle a single client connection through the challenge protocol
        
        Args:
            client_socket: Connected socket for client communication
            client_address: Tuple of (IP, port) for client
        """
        client_ip = client_address[0]
        
        try:
            # Log client connection
            self.total_connections += 1
            self._log(f"New client connected (total: {self.total_connections})", client_address)
            
            # Set socket timeout to prevent hanging connections
            client_socket.settimeout(CONNECTION_TIMEOUT)
            
            # Track whether all rounds completed successfully
            all_rounds_successful = True
            
            # Execute challenge-response protocol for each round
            for round_num in range(1, PROTOCOL_ROUNDS + 1):
                self._log(f"Starting round {round_num}", client_address)
                
                # ==================== SEND CHALLENGE ====================
                
                # Generate random challenge (full 32-bit range)
                challenge = random.randint(0, 0xFFFFFFFF)
                
                # Format challenge message
                challenge_msg = f"CHALLENGE_{round_num}: {challenge}\n"
                
                try:
                    # Send challenge to client
                    client_socket.send(challenge_msg.encode('utf-8'))
                    self._log(f"Sent challenge {challenge} for round {round_num}", client_address)
                    
                except Exception as e:
                    self._log(f"Failed to send challenge for round {round_num}: {e}", client_address)
                    all_rounds_successful = False
                    break
                
                # ==================== RECEIVE RESPONSE ====================
                
                try:
                    # Receive response from client
                    response_data = client_socket.recv(BUFFER_SIZE).decode('utf-8').strip()
                    self._log(f"Received response: {response_data}", client_address)
                    
                except socket.timeout:
                    self._log(f"Timeout waiting for response in round {round_num}", client_address)
                    all_rounds_successful = False
                    break
                    
                except Exception as e:
                    self._log(f"Error receiving response for round {round_num}: {e}", client_address)
                    all_rounds_successful = False
                    break
                
                # ==================== VALIDATE RESPONSE ====================
                
                # Parse response format: "RESPONSE_N: <number>"
                if not response_data.startswith(f"RESPONSE_{round_num}: "):
                    self._log(f"Invalid response format for round {round_num}: {response_data}", client_address)
                    all_rounds_successful = False
                    break
                
                try:
                    # Extract response value
                    response_value = int(response_data.split(": ")[1])
                    
                except (ValueError, IndexError) as e:
                    self._log(f"Failed to parse response value for round {round_num}: {e}", client_address)
                    all_rounds_successful = False
                    break
                
                # Compute expected response
                expected_response = self.compute_expected_response(challenge, round_num)
                
                # Validate response
                if response_value != expected_response:
                    self._log(f"Incorrect response for round {round_num}. Got {response_value}, expected {expected_response}", client_address)
                    all_rounds_successful = False
                    break
                else:
                    self._log(f"Correct response for round {round_num}!", client_address)
            
            # ==================== SEND FINAL RESULT ====================
            
            if all_rounds_successful:
                # Success: send flag
                success_msg = f"SUCCESS! Congratulations!\\n\\nYour flag is: {self.flag}\\n\\n" \
                             f"🎉 You have successfully completed the Flappy Bird CTF challenge! 🎉\\n"
                
                client_socket.send(success_msg.encode('utf-8'))
                
                self._log("🚩 FLAG RETRIEVED! Client completed all challenges successfully", client_address)
                self.successful_challenges += 1
                
            else:
                # Failure: send error message
                failure_msg = "FAILURE: One or more challenges were answered incorrectly.\\n\\n" \
                             "Please try again by reaching level 5 in the game.\\n"
                
                client_socket.send(failure_msg.encode('utf-8'))
                
                self._log("❌ Challenge failed - incorrect responses", client_address)
                
        except Exception as e:
            self._log(f"Unexpected error handling client: {e}", client_address)
            
        finally:
            # Clean up connection
            try:
                client_socket.close()
            except:
                pass
                
            self._log("Connection closed", client_address)
    
    def start(self):
        """Start the CTF server and begin accepting connections"""
        # Create server socket
        server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        
        try:
            # Bind to address and start listening
            server_socket.bind((self.host, self.port))
            server_socket.listen(MAX_CONNECTIONS)
            
            print("=" * 80)
            print("🚀 FLAPPY BIRD CTF SERVER STARTED 🚀")
            print("=" * 80)
            print(f"Server listening on: {self.host}:{self.port}")
            print(f"Challenge flag: {self.flag}")
            print(f"Max connections: {MAX_CONNECTIONS}")
            print("=" * 80)
            print("\\n📊 Server ready - waiting for players to reach level 5...")
            
            # Main server loop
            while self.running:
                try:
                    # Accept new client connection
                    client_socket, client_address = server_socket.accept()
                    
                    # Handle client in a separate thread for concurrency
                    client_thread = threading.Thread(
                        target=self.handle_client,
                        args=(client_socket, client_address),
                        daemon=True
                    )
                    client_thread.start()
                        
                except KeyboardInterrupt:
                    # Handle Ctrl+C gracefully
                    print(f"\\n[{self._timestamp()}] Shutdown requested...")
                    break
                    
                except Exception as e:
                    self._log(f"Error accepting connections: {e}")
                    continue
                    
        except Exception as e:
            self._log(f"Failed to start server: {e}")
            return False
            
        finally:
            # Cleanup
            try:
                server_socket.close()
            except:
                pass
                
            # Print final statistics
            print("\\n" + "=" * 80)
            print("📈 FINAL SERVER STATISTICS")
            print("=" * 80)
            print(f"Total connections: {self.total_connections}")
            print(f"Successful challenges: {self.successful_challenges}")
            success_rate = (self.successful_challenges / max(1, self.total_connections)) * 100
            print(f"Success rate: {success_rate:.1f}%")
            print("=" * 80)
            print("🛑 Server stopped")
            
        return True

# ================================================================
# MAIN ENTRY POINT
# ================================================================

def main():
    """Main function - parse arguments and start server"""
    print("🎮 Flappy Bird CTF Challenge Server")
    print("🔐 Advanced Challenge-Response Protocol")
    print()
    
    # Parse command line arguments if provided
    host = DEFAULT_HOST
    port = DEFAULT_PORT
    
    if len(sys.argv) >= 2:
        host = sys.argv[1]
    if len(sys.argv) >= 3:
        try:
            port = int(sys.argv[2])
        except ValueError:
            print(f"Error: Invalid port number '{sys.argv[2]}'")
            return 1
    
    print(f"🔧 Configuration:")
    print(f"   Host: {host}")
    print(f"   Port: {port}")
    print(f"   Flag: {CTF_FLAG}")
    print()
    
    # Create and start server
    server = FlappyBirdCTFServer(host, port)
    
    try:
        success = server.start()
        return 0 if success else 1
        
    except Exception as e:
        print(f"💥 Fatal error: {e}")
        return 1

if __name__ == "__main__":
    exit(main())