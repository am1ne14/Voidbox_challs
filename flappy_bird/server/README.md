Flappy Bird CTF server
======================

This directory contains a simple Python server that implements the challenge/response
protocol used by `src/network.c` in the Flappy Bird project.

Files
- server.py - Python 3 TCP server, configurable bind IP/port and flag.

Quick start (on your VPS with IP 142.93.103.182)
1. Install Python 3 if necessary (Debian/Ubuntu):

```sh
sudo apt update
sudo apt install -y python3
```

2. Copy `server.py` to the VPS (or git clone the repo there). Make the file executable:

```sh
chmod +x server.py
```

3. Edit the flag (optional):
Open `server.py` and set the `FLAG` variable near the top to your real flag text.

4. Run the server (listen on all interfaces port 1337):

```sh
./server.py --bind 0.0.0.0 --port 1337 --flag "FLAG{your_real_flag_here}"
```

If you prefer to run in background, use nohup or systemd. Example (nohup):

```sh
nohup ./server.py --bind 0.0.0.0 --port 1337 --flag "FLAG{your_real_flag_here}" &
```

Firewall (allow port 1337) - UFW example:

```sh
sudo ufw allow 1337/tcp
sudo ufw reload
```

Or with iptables:

```sh
sudo iptables -I INPUT -p tcp --dport 1337 -j ACCEPT
```

Notes about the game client
---------------------------
- The game client (`src/network.c`) decodes an obfuscated `server_data[]` at runtime using a key
  derived from in-game values (score, bird_x, bird_y). In the original source that decoding
  yields `127.0.0.1:1337` for typical in-game state. That means the shipped game will attempt
  to connect to localhost by default.

- To point the game at your VPS (142.93.103.182), you can either:
  1) Rebuild the game after modifying `decode_server_info` in `src/network.c` to return your VPS IP and port
     (recommended for testing). For example, replace the function body with:

```c
static void decode_server_info(int score, float bird_x, float bird_y, char* out_ip, int* out_port) {
    strcpy(out_ip, "142.93.103.182");
    *out_port = 1337;
}
```

  Then rebuild with `make` and run the game binary on a machine that can reach your VPS.

  2) Alternatively, run the game on the VPS itself (install SDL and dependencies) so that
     localhost points to the VPS. This is heavier.

- I can apply a small patch to `src/network.c` to hardcode your VPS IP and port if you want — tell me
  and I'll create the patch for you.

Security notes
--------------
- This server is intentionally simple for CTF use. If you deploy it publicly, consider:
  - Running under a dedicated unprivileged user
  - Using systemd with Restart and limiting resources
  - Logging and monitoring
  - Replacing the in-memory flag with a safe storage mechanism

Support
-------
If you'd like, I can:
- Patch `src/network.c` to point at your VPS and rebuild the game (if you want that change in the repo), or
- Provide a small test client that runs the exact sequence expected by the game for offline testing.
