# C HTTP Server

A multithreaded HTTP server written from scratch in C using Unix system calls.

## Features
* **Zero-Copy I/O:** Uses `sendfile()` to transfer data directly from disk to socket.
* **Concurrency:** Handles multiple clients simultaneously using `fork()`.
* **Process Management:** Automatic zombie process cleanup using signals.
* **Security:** Blocks directory traversal attacks (`../`).

## How to Run

1. **Compile the code:**
   ```bash
   gcc src/Main.c src/Server.c -o server
   ```

2. **Start the server:**
   ```bash
   ./server
   ```

3. **Open in browser:**
   
   Go to http://localhost:8080
