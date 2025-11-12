#!/usr/bin/env python3

import socket
import threading
import time
import random
import struct
import sys
import signal
from datetime import datetime


DEFAULT_HOST = '0.0.0.0'
DEFAULT_PORT = 1337
MAX_CONNECTIONS = 50
CONNECTION_TIMEOUT = 10

PROTOCOL_ROUNDS = 3
BUFFER_SIZE = 1024

ROUND1_MULTIPLIER = 0x20457298
ROUND1_XOR_KEY = 0x8A3F5B71
ROUND2_ROTATE_BITS = 5
ROUND2_ADD_CONSTANT = 0x6E924C85
ROUND3_INITIAL_XOR = 0xF1D8A629
ROUND3_MIXING_ITERATIONS = 16
ROUND3_MIXING_CONSTANT = 0x4B7E92D3

CTF_FLAG = "VOIDB0X{fl4ppy_m4st3r_l3v3l_5_4ch13v3d}"

class FlappyBirdCTFServer:
    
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
        timestamp = self._timestamp()
        if client_addr:
            log_entry = f"[{timestamp}] {message} (client: {client_addr[0]}:{client_addr[1]})"
        else:
            log_entry = f"[{timestamp}] {message}"
            
        # Print to console
        print(log_entry)
        
        # Also write to log file
        try:
            with open("ctf_server.log", "a", encoding="utf-8") as log_file:
                log_file.write(log_entry + "\n")
                log_file.flush()
        except Exception as e:
            print(f"Failed to write to log file: {e}")
            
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
            self.total_connections += 1
            self._log(f"New connection #{self.total_connections}", client_address)
            
            client_socket.settimeout(CONNECTION_TIMEOUT)
            
            all_rounds_successful = True
            
            for round_num in range(1, PROTOCOL_ROUNDS + 1):
                self._log(f"Starting round {round_num}", client_address)
                
                # ==================== SEND CHALLENGE ====================
                
                # Generate random challenge (full 32-bit range)
                challenge = random.randint(0, 0xFFFFFFFF)
                
                challenge_msg = f"CHALLENGE_{round_num}: {challenge}\n"
                
                try:
                    client_socket.send(challenge_msg.encode('utf-8'))
                    self._log(f"Sent challenge {challenge} (round {round_num})", client_address)
                    
                except Exception as e:
                    self._log(f"Failed to send challenge: {e}", client_address)
                    all_rounds_successful = False
                    break
                
                try:
                    response_data = client_socket.recv(BUFFER_SIZE).decode('utf-8').strip()
                    self._log(f"Received: {response_data}", client_address)
                    
                except socket.timeout:
                    self._log(f"Timeout in round {round_num}", client_address)
                    all_rounds_successful = False
                    break
                    
                except Exception as e:
                    self._log(f"Receive error: {e}", client_address)
                    all_rounds_successful = False
                    break
                
                if not response_data.startswith(f"RESPONSE_{round_num}: "):
                    self._log(f"Invalid format: {response_data}", client_address)
                    all_rounds_successful = False
                    break
                
                try:
                    response_value = int(response_data.split(": ")[1])
                    
                except (ValueError, IndexError) as e:
                    self._log(f"Parse error: {e}", client_address)
                    all_rounds_successful = False
                    break
                
                expected_response = self.compute_expected_response(challenge, round_num)
                
                if response_value != expected_response:
                    self._log(f"WRONG! Got {response_value}, expected {expected_response}", client_address)
                    all_rounds_successful = False
                    break
                else:
                    self._log(f"Correct response for round {round_num}", client_address)
            
            if all_rounds_successful:
                success_msg = f"\\n\\n\\nSUCCESS! \\nHere is your Flag :{self.flag}\\n\n\\n"
                
                client_socket.send(success_msg.encode('utf-8'))
                
                self._log("🚩 FLAG DELIVERED! 🚩", client_address)
                self.successful_challenges += 1
                
            else:
                failure_msg = "FAILURE: One or more challenges were answered incorrectly.\\n\\n" \
                             "Please try again by reaching level 5 in the game.\\n"
                
                self._log("Challenge failed", client_address)
                
                client_socket.send(failure_msg.encode('utf-8'))
                
        except Exception as e:
            self._log(f"Connection error: {e}", client_address)
            
        finally:
            try:
                client_socket.close()
            except:
                pass
            self._log("Connection closed", client_address)
    
    def start(self):
        """Start the CTF server and begin accepting connections"""
        server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        
        self._log("=" * 50)
        self._log("CTF SERVER STARTING")
        self._log("=" * 50)
        
        try:
            server_socket.bind((self.host, self.port))
            server_socket.listen(MAX_CONNECTIONS)
            
            self._log(f"CTF Server listening on {self.host}:{self.port}")
            self._log(f"Flag: {self.flag}")
            
            while self.running:
                try:
                    client_socket, client_address = server_socket.accept()
                    
                    # Handle client in a separate thread for concurrency
                    client_thread = threading.Thread(
                        target=self.handle_client,
                        args=(client_socket, client_address),
                        daemon=True
                    )
                    client_thread.start()
                        
                except KeyboardInterrupt:
                    break
                    
                except Exception as e:
                    continue
                    
        except Exception as e:
            return False
            
        finally:
            try:
                server_socket.close()
            except:
                pass
                
        return True

# ================================================================
# MAIN ENTRY POINT
# ================================================================

def main():
    host = DEFAULT_HOST
    port = DEFAULT_PORT
    
    if len(sys.argv) >= 2:
        host = sys.argv[1]
    if len(sys.argv) >= 3:
        try:
            port = int(sys.argv[2])
        except ValueError:
            return 1
    
    server = FlappyBirdCTFServer(host, port)
    
    try:
        success = server.start()
        return 0 if success else 1
        
    except Exception as e:
        return 1

if __name__ == "__main__":
    exit(main())