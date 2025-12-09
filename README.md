# TCP Ping-Pong (Two Processes, One Binary)

This project demonstrates a simple **ping-pong** interaction between two processes using **TCP sockets** on localhost.  
A single C++ program:

- Creates a listening TCP socket.
- Uses `fork()` to spawn a **client** process.
- The original (parent) process acts as the **server**.
- They exchange an integer "ball" back and forth for a fixed number of iterations.
- The client simulates **useful work** using `sleep` before returning the ball.

---

## How It Works

- **Server**:
    - Listens on a fixed port (`5000` by default).
    - Accepts one connection from the client.
    - In each iteration:
        - Sends an integer value (`ball`) to the client.
        - Waits for the incremented value to be sent back.
        - Logs when it sends and receives the ball.

- **Client**:
    - Connects to `127.0.0.1:5000`.
    - In each iteration:
        - Receives the ball from the server.
        - Logs that it received the ball.
        - Sleeps for a short duration to simulate work.
        - Increments the value and sends it back.
        - Logs that it sent the ball back.

- The number of exchanges is controlled by a constant in the code (`N_ITERS`).

This is a minimal example of:
- Inter-process communication (IPC) via TCP.
- A request/response pattern between two processes.
- Using `fork()` to create separate client/server roles in one binary.

---

## Requirements

- POSIX-compatible system (Linux, macOS, etc.).
- C++11 or newer compiler.
- CMake ≥ 3.10 (if building with CMake).

---

## Build (with CMake)

From the repository root:

```bash
mkdir build
cd build
cmake ..
cmake --build .

