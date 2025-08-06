# Dynamic Thread Pool Server

A lightweight, high-performance C server that demonstrates a dynamic thread pool architecture. The server listens for TCP connections and reverses any string sent to it, showcasing its ability to handle multiple clients concurrently while efficiently managing system resources.

![Server Features](https://img.shields.io/badge/Language-C-blue.svg)
![Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20macOS-orange.svg)
![License](https://img.shields.io/badge/License-MIT-green.svg)

---

## Features

-   *Dynamic Thread Scaling:* The server automatically adjusts the number of active worker threads based on real-time server load. It gracefully scales up to handle traffic spikes and scales back down during idle periods to conserve resources.
-   *Concurrent Client Handling:* Capable of managing multiple simultaneous client connections, making it suitable for high-traffic applications.
-   *Efficient Resource Management:* Uses a custom-built, linked-list-based thread pool to avoid the overhead of creating new threads for every request.
-   *Robust and Thread-Safe:* All shared data structures are protected by mutexes to prevent race conditions and ensure stable, reliable operation under pressure.
-   *Configurable and Verbose:* Supports command-line arguments for easy configuration and provides detailed, real-time logging for monitoring and debugging.

## Architecture

The server's core is a sophisticated thread pool built on a *singly linked list*. This design was chosen over a simple array to allow for truly dynamic and efficient management of threads without the complexities of re-indexing or memory fragmentation.

1.  *Main Thread:* The main thread is responsible for accepting new client connections.
2.  *Client Queue:* Accepted connections are placed into a thread-safe producer-consumer queue.
3.  *Worker Threads:* A pool of worker threads consumes connections from the queue. Each worker handles a single client request (reversing the string) and then returns to the pool to await more work.
4.  *Scaling Monitor:* A dedicated background thread monitors the client queue size every two seconds.
    -   If the queue has work and the pool is below capacity, it *adds a new worker thread*.
    -   If the queue is empty and the pool is above its minimum size, it *removes idle worker threads*.

This architecture ensures the server remains responsive and efficient, whether it's handling one client or hundreds.

# How to Build

The project uses a standard Makefile for easy compilation.

## 1. Clone the repository
```
git clone https://github.com/AhanShankar/thread-pool-server
cd thread-pool-server
```

## 2. Compile the server
```make```

## 3. (Optional) Clean the build files
```make clean```


The compiled binary will be located at build/server.

# Usage

1.  *Start the Server:*
    ```bash ./build/server```
    
    You can also specify the initial number of threads and the queue size:

    *Start with 4 threads and a queue size of 20*
    
    ```./build/server -t 4 -q 20```
    

3.  *Connect with a Client:*
    Open another terminal and use a tool like netcat (nc) to connect to the server.

    ```
    bash
    nc localhost 8080
    ```
    

4.  *Send a Message:*
    Type any string and press Enter. The server will immediately respond with the reversed string.

    
    ```
    Hello!
    !olleH
    ```

5.  *Monitor Server Activity:*
    You can observe the server's dynamic scaling and other activities by tailing the log file:
    bash
    ```tail -f server.log```
    

# Configuration

The server can be configured with the following command-line arguments:

| Short | Long      | Description                  | Default |
|-------|-----------|------------------------------|---------|
| -t  | --threads | Initial number of worker threads | 2     |
| -q  | --queue   | Internal client queue size     | 10    |
| -h  | --help    | Show the help message          | N/A     |

---

This project is intended as a practical example of advanced concurrency patterns in C. Feel free to fork, modify, and experiment with it.
