#!/usr/bin/env python3
"""
Simple challenge-response server for the Flappy Bird CTF module.

Behavior:
- Listens on specified IP:port (default 0.0.0.0:1337)
- For each TCP client, performs 3 rounds:
  - Send: "CHALLENGE_<round>: <uint32>\n"
  - Expect: "RESPONSE_<round>: <uint32>\n"
  - Verify response equals compute_response(challenge, round)
- If all 3 correct, replies with the flag text and closes connection.
- Otherwise replies with a failure message and closes.

Configure the FLAG variable below before running.
"""

import argparse
import socket
import struct
import random
import threading
import sys

# Put your real flag here
FLAG = "FLAG{replace_this_with_real_flag}"

# Compute response must match the game's compute_response()
# Ported from src/network.c compute_response implementation.

def compute_response(challenge: int, round_no: int) -> int:
    r = int(challenge) & 0xFFFFFFFF
    if round_no == 1:
        r = (r * 0x1337) ^ 0xDEADBEEF
    elif round_no == 2:
        # rotate left 5
        r = ((r << 5) & 0xFFFFFFFF) | (r >> (32 - 5))
        r = (r + 0xCAFEBABE) & 0xFFFFFFFF
    elif round_no == 3:
        r = r ^ 0x31337
        for i in range(16):
            r = ((r << 1) & 0xFFFFFFFF) ^ (r >> 31)
            r = r ^ ((i * 0xA5A5A5A5) & 0xFFFFFFFF)
    else:
        r = (r + 42) & 0xFFFFFFFF
    return r & 0xFFFFFFFF


class ChallengeServer:
    def __init__(self, bind_ip='0.0.0.0', bind_port=1337, flag=FLAG):
        self.bind_ip = bind_ip
        self.bind_port = bind_port
        self.flag = flag
        self.sock = None
        self.running = False

    def start(self):
        self.sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        self.sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.sock.bind((self.bind_ip, self.bind_port))
        self.sock.listen(5)
        self.running = True
        print(f"[server] Listening on {self.bind_ip}:{self.bind_port}")
        try:
            while self.running:
                client, addr = self.sock.accept()
                print(f"[server] Connection from {addr}")
                t = threading.Thread(target=self.handle_client, args=(client, addr), daemon=True)
                t.start()
        finally:
            self.sock.close()

    def stop(self):
        self.running = False
        if self.sock:
            self.sock.close()

    def send_line(self, client_sock, line: str):
        try:
            client_sock.sendall(line.encode('ascii'))
        except Exception as e:
            print(f"[server] send error: {e}")

    def recv_line(self, client_sock, timeout=10.0) -> str:
        client_sock.settimeout(timeout)
        data = b''
        try:
            while True:
                ch = client_sock.recv(1)
                if not ch:
                    break
                data += ch
                if ch == b'\n' or len(data) > 4096:
                    break
        except socket.timeout:
            return ''
        except Exception:
            return ''
        return data.decode('ascii', errors='ignore')

    def handle_client(self, client_sock, addr):
        try:
            for round_no in range(1, 4):
                challenge = random.getrandbits(32)
                line = f"CHALLENGE_{round_no}: {challenge}\n"
                self.send_line(client_sock, line)
                # receive response
                resp = self.recv_line(client_sock)
                if not resp:
                    print(f"[server] No response for round {round_no} from {addr}")
                    client_sock.close()
                    return
                # parse expected format
                try:
                    prefix = f"RESPONSE_{round_no}:"
                    if prefix not in resp:
                        print(f"[server] Bad format from {addr}: {resp.strip()}")
                        client_sock.sendall(b"FAILURE: bad format\n")
                        client_sock.close()
                        return
                    # extract integer after colon
                    parts = resp.split(':', 1)
                    val = int(parts[1].strip())
                except Exception as e:
                    print(f"[server] Parse error from {addr}: {e}, got: {resp}")
                    client_sock.sendall(b"FAILURE: parse error\n")
                    client_sock.close()
                    return

                expected = compute_response(challenge, round_no)
                if (val & 0xFFFFFFFF) != expected:
                    print(f"[server] Wrong response from {addr} for round {round_no}: got {val}, expected {expected}")
                    client_sock.sendall(b"FAILURE: wrong response\n")
                    client_sock.close()
                    return
                else:
                    print(f"[server] Round {round_no} OK for {addr}")

            # All rounds passed
            client_sock.sendall((self.flag + "\n").encode('ascii'))
            print(f"[server] Delivered flag to {addr}")
        finally:
            client_sock.close()


def main():
    parser = argparse.ArgumentParser(description='Flappy Bird CTF challenge server')
    parser.add_argument('--bind', '-b', default='0.0.0.0', help='Bind IP (default 0.0.0.0)')
    parser.add_argument('--port', '-p', type=int, default=1337, help='Port (default 1337)')
    parser.add_argument('--flag', '-f', default=FLAG, help='Flag to return on success')
    args = parser.parse_args()

    srv = ChallengeServer(bind_ip=args.bind, bind_port=args.port, flag=args.flag)
    try:
        srv.start()
    except KeyboardInterrupt:
        print('\n[server] Shutting down')
        srv.stop()


if __name__ == '__main__':
    main()
