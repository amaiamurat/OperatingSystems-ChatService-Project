# Multi-User Chat Server

A multithreaded client-server chat application developed in C using TCP socket programming. The project implements a command-based communication system that allows multiple users to communicate through shared chat rooms and private direct messages (DMs).

## Project Overview

This project implements a multi-user chat server using the operating system's socket API. Multiple clients can connect to the server simultaneously, create and join chat rooms, communicate with other users, and establish private connections.

The server manages users, chat rooms, and direct connections through dynamically allocated data structures. Because multiple client threads access shared resources concurrently, synchronization mechanisms are used to prevent race conditions and maintain data consistency.

Clients interact with the server through a TCP connection using a terminal-based client such as Telnet.

## Features

- **Multi-User Communication:** Supports multiple clients connected to the server simultaneously.
- **User Management:** Automatically assigns guest usernames to new connections and allows users to change their usernames.
- **Chat Rooms:** Allows users to create, join, and leave chat rooms.
- **Private Messaging:** Supports direct communication between individual users.
- **User and Room Management:** Allows clients to view connected users and available chat rooms.
- **Concurrent Client Handling:** Uses multithreading to handle multiple client connections independently.
- **Thread Synchronization:** Uses mutex locks and reader-writer synchronization to protect shared data structures.
- **Graceful Shutdown:** Handles server termination and cleans up allocated resources and active connections.

## Available Commands

| Command | Description |
|---|---|
| `login <username>` | Change your guest username. |
| `create <room>` | Create a new chat room. |
| `join <room>` | Join an existing chat room. |
| `leave <room>` | Leave a chat room. |
| `users` | Display connected users. |
| `rooms` | Display available chat rooms. |
| `connect <user>` | Establish a private connection with another user. |
| `disconnect <user>` | Remove a private connection with another user. |
| `exit` or `logout` | Disconnect from the server. |

### Default Behavior

When a client initially connects:
- The server automatically assigns a guest username based on the client's socket descriptor (e.g., `guest20`).
- The client is automatically added to the default chat room, `Lobby`.
- Users can participate in multiple chat rooms simultaneously.
- Users can establish private connections with multiple other users.

Messages are distributed according to the sender's room memberships and established direct connections.

## Technologies & Concepts

**Languages and Development Tools**
- C
- Codio
- Linux / Unix command-line environment
- Makefile

**Networking**
- TCP/IP
- Socket programming
- Client-server architecture
- Socket system calls (`socket()`, `setsockopt()`, `bind()`, `listen()`, and `accept()`)

**Operating Systems Concepts**
- POSIX threads (pthreads)
- Mutex locks
- Reader-writer synchronization
- Race condition prevention
- Concurrent execution
- Dynamic memory allocation
- Linked lists and shared data structures
- Signal handling and resource cleanup

## Getting Started

### Prerequisites

- A Linux or Unix-based environment (or Codio workspace).
- GCC compiler.
- Make build utility.
- Telnet client.

### Compilation

Clone the repository and navigate to the project directory.

Compile the server using the provided Makefile:

```bash
make server
```

### Running the Server

Start the server:

```bash
./server
```

The server listens for incoming TCP connections on port `8888`.

### Connecting to the Server

Open a separate terminal and connect using Telnet:

```bash
telnet localhost 8888
```

Each additional terminal can be used to simulate another client connecting to the server.

Once connected, clients can begin using the available chat commands.

### Connecting Through Codio

When running the server inside Codio, use the Codio box's hostname when connecting from an external terminal or another workspace. Codio may require SSH key configuration to establish secure connections between environments.

## Project Structure

The project uses separate source files to organize server operations, client handling, and data structure management.

| File | Responsibility |
|---|---|
| `server.c` | Server initialization, socket configuration, client acceptance, and shutdown handling. |
| `server_client.c` | Client command processing, communication, and message distribution. |
| `list.c` | Linked-list operations used to manage shared data. |
| `Makefile` | Compilation and build instructions. |

## Challenges & Learning Outcomes

This project provided hands-on experience applying operating systems and networking concepts to a concurrent application.

Key learning outcomes included:

- Implementing TCP socket communication between clients and a server.
- Managing multiple simultaneous client connections using threads.
- Designing shared data structures to track users, rooms, and private connections.
- Implementing synchronization mechanisms to protect shared resources.
- Understanding the challenges of concurrent access and preventing race conditions.
- Managing dynamically allocated memory and cleaning up resources during client disconnections and server shutdown.
- Testing network communication using Telnet and multiple terminal sessions.

**Project Type:** Operating Systems / Network Programming  
**Language:** C  
**Environment:** Codio  
**Communication Protocol:** TCP/IP  
**Client:** Telnet
