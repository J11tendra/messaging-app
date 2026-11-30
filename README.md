# Multi-User Client-Server Messaging Application

<<<<<<< HEAD
A robust, multi-threaded client-server messaging system implemented in **C++17 (Linux)** demonstrating core Operating System concepts.

---

## 📋 Table of Contents
1. [Overview & Core OS Concepts](#-overview--core-os-concepts)
2. [System Architecture](#-system-architecture)
3. [Repository Structure](#-repository-structure)
4. [Wire Protocol & Packet Anatomy](#-wire-protocol--packet-anatomy)
5. [Commands & Responses](#-commands--responses)
6. [Compilation & Build Guide (Linux)](#-compilation--build-guide-linux)
7. [Step-by-Step Demonstration Guide (Evaluation Checklist)](#-step-by-step-demonstration-guide-evaluation-checklist)

---

## 🎯 Overview & Core OS Concepts

This project implements a multi-user messaging system meeting all project document requirements:

| OS Concept | Practical Application in Project | Source Location |
| :--- | :--- | :--- |
| **Process Management** | Client and server run as independent standalone processes. Server manages multiple simultaneous client processes. | `src/server/server_main.cpp`, `src/client/client_main.cpp` |
| **Concurrency & Threading** | **Server:** Worker thread dispatch per client (`std::thread`).<br>**Client:** Dual-threaded CLI (interactive UI thread + background receiver thread). | `src/server/client_handler.cpp`, `src/client/receiver_thread.cpp` |
| **Synchronization** | Thread-safe in-memory session management and synchronized SQLite database operations using `std::mutex` and `std::lock_guard`. | `src/server/session_manager.cpp`, `src/database/db.cpp` |
| **Inter-Process Communication (IPC)** | Reliable connection-oriented byte stream communication implemented using POSIX TCP Sockets (`AF_INET`, `SOCK_STREAM`). | `src/common/protocol.cpp` |
| **File System & Persistence** | Server-side persistence using **SQLite3** for message storage, offline queuing, conversation history, and authorized users. | `src/database/db.cpp` |
| **Signal Handling** | Graceful shutdown handling on both server (`SIGINT` broadcast to all clients) and client (`SIGINT` disconnect). | `src/server/server_main.cpp`, `src/client/client_main.cpp` |

---

## 🏗️ System Architecture

```text
+-------------------+           +---------------------------------------+           +-------------------+
|   Client Process  |           |             Server Process            |           |   Client Process  |
|      (Alice)      |           |                                       |           |       (Bob)       |
|  +-------------+  |   TCP     |  +---------------------------------+  |   TCP     |  +-------------+  |
|  | CLI Thread  | <==========> |  | Accept Loop & Worker Dispatcher |  | <==========> |  | CLI Thread  |  |
|  +-------------+  |  (Socket) |  +---------------------------------+  |  (Socket) |  +-------------+  |
|  +-------------+  |           |                  |                    |           |  +-------------+  |
|  | Receiver Th |  |           |  +---------------------------------+  |           |  | Receiver Th |  |
|  +-------------+  |           |  | Session Manager (Mutex Protected) |           |  +-------------+  |
+-------------------+           |  +---------------------------------+  |           +-------------------+
                                |                  |                    |
                                |  +---------------------------------+  |
                                |  | Persistent SQLite Database      |  |
                                |  | (users & messages tables)       |  |
                                |  +---------------------------------+  |
                                +---------------------------------------+
```

---

## 📁 Repository Structure

```text
messaging-app/
├── docs/
│   └── Design_Document.docx    # Formal group design document
├── include/                    # Clean modular header files
│   ├── protocol.h              # Binary network packet & IPC definitions
│   ├── db.h                    # Persistent SQLite database interface
│   ├── session_manager.h       # Thread-safe in-memory active sessions
│   ├── client_handler.h        # Server worker thread entry point
│   └── receiver_thread.h       # Client background listener thread
├── src/                        # Modular source code
│   ├── common/
│   │   └── protocol.cpp        # Socket send/recv loops, endian translation
│   ├── database/
│   │   └── db.cpp              # Database schemas, queries & thread synchronization
│   ├── server/
│   │   ├── session_manager.cpp # Session mapping (user <-> socket_fd)
│   │   ├── client_handler.cpp  # Command dispatch, message routing & queueing
│   │   └── server_main.cpp     # Server process entry, listener & SIGINT handler
│   └── client/
│       ├── receiver_thread.cpp # Asynchronous incoming packet handler
│       └── client_main.cpp     # Interactive CLI and connection management
├── tests/
│   ├── test_db.cpp             # Automated unit tests for database and persistence
│   └── run_tests.sh            # Automated test runner script
├── Makefile                    # Linux build file
└── README.md                   # Complete system documentation
=======
A multi-threaded client-server messaging system in **C++17 for Linux** that demonstrates core
Operating System concepts: processes, threads, synchronization, socket IPC, I/O multiplexing,
persistent storage and signal handling.

---

## Contents
1. [OS concepts used](#os-concepts-used)
2. [Architecture](#architecture)
3. [Repository structure](#repository-structure)
4. [Wire protocol](#wire-protocol)
5. [Commands](#commands)
6. [Concurrency and synchronization design](#concurrency-and-synchronization-design)
7. [Build and run](#build-and-run)
8. [Tests](#tests)
9. [Demonstration guide](#demonstration-guide)

---

## OS concepts used

| Concept | How it is used | Where |
| :--- | :--- | :--- |
| **Process management** | Server and every client are separate processes. | `server_main.cpp`, `client_main.cpp` |
| **Concurrency & threading** | Server: one worker thread per client, joined at shutdown. Client: CLI thread + receiver thread. | `client_handler.cpp`, `connection_tracker.cpp`, `receiver_thread.cpp` |
| **Synchronization** | `std::mutex` for the online-user table, one send lock per socket, one delivery lock per user, one database lock, one console lock. | `session_manager.*`, `db.cpp`, `console.cpp` |
| **IPC** | TCP sockets (`AF_INET`, `SOCK_STREAM`) with fixed-size framed packets. | `network.cpp`, `protocol.h` |
| **I/O management** | `poll()` multiplexes the listening socket, server console (stdin) and a signal pipe; the client `poll()`s stdin and a wake-up pipe. | `server_main.cpp`, `client_main.cpp` |
| **File system & persistence** | SQLite database for messages; valid users in a text file. | `db.cpp`, `config/users.txt` |
| **Signal handling** | `SIGINT`/`SIGTERM` handled with the self-pipe trick (handler only calls `write()`); `SIGPIPE` ignored. | `server_main.cpp`, `client_main.cpp` |

---

## Architecture

```text
   Client process (Rouchelle)                Server process                       Client process (Tanvi)
 +-------------------------+      +--------------------------------------+      +-------------------------+
 | main thread             |      | main thread: poll()                  |      | main thread             |
 |  poll(stdin, wake pipe) | TCP  |   listen socket -> accept + spawn    | TCP  |  poll(stdin, wake pipe) |
 |  parse cmd -> Packet ---+=====>|   stdin         -> console commands  |<=====+--- parse cmd -> Packet  |
 |                         |      |   signal pipe   -> graceful shutdown |      |                         |
 | receiver thread         |      |                                      |      | receiver thread         |
 |  recv() -> print <------+======+ worker (Rouchelle)   worker (Tanvi)  +======+-> recv() -> print       |
 +-------------------------+      |        |  handle_command()  |        |      +-------------------------+
                                  |        v                    v        |
                                  |  SessionManager (online users, mutex)|
                                  |  UserRegistry   (valid users, r/o)   |
                                  |  SQLite db      (messages, mutex)    |
                                  +--------------------------------------+
```

Clients never talk to each other directly: every message is routed through the server, and only
the server stores messages. Clients keep nothing on disk.

**Message flow for `sendmessage Tanvi hi`:** Rouchelle's CLI thread sends `CMD_SEND_MSG` → Rouchelle's
worker checks `Tanvi` is a valid user → takes Tanvi's delivery lock → if Tanvi is online, pushes
`MSG_REALTIME` on Tanvi's socket (under Tanvi's send lock) and stores the message as read; otherwise
stores it as unread → replies to Rouchelle. Tanvi's receiver thread prints `Message from Rouchelle: hi`.

---

## Repository structure

```text
messaging-app/
├── config/users.txt              List of valid users (one per line)
├── include/                      Headers
├── src/
│   ├── common/                   Shared by client and server
│   │   ├── protocol.cpp          Packet fields and factories
│   │   ├── network.cpp           Sockets: framing, connect, listen      (networking)
│   │   └── console.cpp           Thread-safe console output
│   ├── database/
│   │   └── db.cpp                SQLite message store                    (database)
│   ├── server/
│   │   ├── server_main.cpp       Start-up, poll() loop, shutdown
│   │   ├── client_handler.cpp    Worker thread: login + command loop     (threading)
│   │   ├── connection_tracker.cpp  Tracks sockets and joins worker threads (threading)
│   │   ├── command_handler.cpp   sendmessage / getmessages / ...         (command handling)
│   │   ├── session_manager.cpp   Online users, send and delivery locks   (synchronization)
│   │   └── user_registry.cpp     Valid-user list
│   └── client/
│       ├── client_main.cpp       CLI loop, connect/disconnect
│       ├── client_commands.cpp   Command parsing -> request packets      (command handling)
│       └── receiver_thread.cpp   Displays incoming messages              (threading)
├── tests/                        Unit tests + 5-client integration test
├── docs/Design_Document.docx
└── Makefile
>>>>>>> origin/master
```

---

<<<<<<< HEAD
## 📡 Wire Protocol & Packet Anatomy

All communication over TCP sockets uses a binary-packed structure `Packet` (exactly 1,096 bytes) defined in `include/protocol.h`:

```text
+---------------------+---------------------+-------------------------------+-------------------------------+
| type (uint16_t)     | status (uint16_t)   | sender (char[32])             | recipient (char[32])          |
| 2 bytes             | 2 bytes             | 32 bytes                      | 32 bytes                      |
+---------------------+---------------------+-------------------------------+-------------------------------+
| payload_len (uint32_t)                    | payload (char[1024])                                          |
| 4 bytes                                   | 1024 bytes (null-terminated)                                  |
+-------------------------------------------+---------------------------------------------------------------+
Total: 1,096 bytes
```

- Multi-byte integers (`type`, `status`, `payload_len`) are serialized using network byte order (`htons`/`ntohs`, `htonl`/`ntohl`).
- Socket transmission uses exact byte loops with `EINTR` handling and `MSG_NOSIGNAL` to avoid socket termination signals.

---

## 💬 Commands & Responses

### Client Commands
| Command | Syntax | Description |
| :--- | :--- | :--- |
| `connect` | `connect <server IP> <user Name>` | Connects to server, authenticates and registers the user into SQLite, and plays back unread messages. |
| `sendmessage` | `sendmessage <user> <message>` | Sends a message to `<user>`. Delivered immediately if online; queued in SQLite if offline. Displays an error if `<user>` is not registered. |
| `getmessages` | `getmessages <user>` | Retrieves full two-way chronological chat history exchanged with `<user>`. |
| `deletemessages` | `deletemessages <user>` | Permanently deletes all messages exchanged with `<user>` from the server database. |
| `getuserlist` | `getuserlist` | Lists all users currently connected to the server. |
| `shutdown` | `shutdown` | Disconnects from server and terminates client process gracefully. |

### Message & Notification Formats
- **Real-Time Incoming Message:**
  ```text
  Message from <sender>: <message text>
  ```
- **Offline Unread Message (Delivered at login):**
  ```text
  [Unread] Message from <sender>: <message text>
  ```
- **Server Shutdown Broadcast:**
  ```text
  Server shutting down...
  ```

---

## 🔨 Compilation & Build Guide (Linux)

### Prerequisites
- GCC / G++ (supporting C++17)
- SQLite3 development library (`libsqlite3-dev` on Ubuntu/Debian, `sqlite-devel` on Fedora/RHEL)
- GNU Make

To install dependencies on Debian/Ubuntu:
```bash
sudo apt-get update
sudo apt-get install -y build-essential libsqlite3-dev
```

### Build Commands
```bash
# Build server, client, and unit tests
make

# Build individual targets
make server
make client
make test_db

# Run automated unit tests
make test

# Clean all build artifacts and test databases
make clean
```

---

## 🧪 Step-by-Step Demonstration Guide (Evaluation Checklist)

This guide walks through every item required by the project evaluation rubric.

### 1. Launch the Server
In **Terminal 1**:
```bash
./bin/server
# Or specify custom port and db: ./bin/server 8080 data/server.db
```
The server starts, initializes `data/server.db` (clean, empty user directory), and listens on port 8080. It automatically registers each new user upon their first connection.

---

### 2. Connect At Least 5 Concurrent Clients
Launch 5 separate terminals and run:

- **Terminal 2 (Alice):**
  ```bash
  ./bin/client
  > connect 127.0.0.1 alice
  # Or directly: ./bin/client 127.0.0.1 alice
  ```
- **Terminal 3 (Bob):**
  ```bash
  ./bin/client 127.0.0.1 bob
  ```
- **Terminal 4 (Charlie):**
  ```bash
  ./bin/client 127.0.0.1 charlie
  ```
- **Terminal 5 (David):**
  ```bash
  ./bin/client 127.0.0.1 david
  ```
- **Terminal 6 (Eve):**
  ```bash
  ./bin/client 127.0.0.1 eve
  ```

**Verify:**
In Alice's terminal, type:
```text
> getuserlist
```
**Output:**
```text
Online users (5): alice, bob, charlie, david, eve
```

---

### 3. Duplicate Login Prevention Test
In **Terminal 7**, attempt to log in as `alice` while Alice is already connected:
```bash
./bin/client
> connect 127.0.0.1 alice
```
**Output:**
```text
[connect failed] User 'alice' is already connected from another session.
```
**Result:** Rejected as required by specification.

---

### 4. Real-Time Messaging Test
In **Terminal 2 (Alice)**:
```text
> sendmessage bob Hello Bob, are you online?
```
**Observe:**
- On Alice's console: `Message delivered to bob.`
- In **Terminal 3 (Bob)**, real-time message appears instantly:
  ```text
  Message from alice: Hello Bob, are you online?
  ```
In **Terminal 3 (Bob)**, reply:
```text
> sendmessage alice Yes Alice, I am here!
```
- In **Terminal 2 (Alice)**, message appears instantly:
  ```text
  Message from bob: Yes Alice, I am here!
  ```

---

### 5. Offline Message Queuing Test
1. Disconnect Bob in **Terminal 3**:
   ```text
   > shutdown
   ```
2. In **Terminal 2 (Alice)**, check user list:
   ```text
   > getuserlist
   ```
   Bob is no longer in the online list.
3. Alice sends a message to offline Bob:
   ```text
   > sendmessage bob Please read this when you log in tomorrow.
   ```
   Alice sees:
   ```text
   User 'bob' is offline. Message queued for delivery at next login.
   ```
4. Re-launch Bob in **Terminal 3**:
   ```bash
   ./bin/client 127.0.0.1 bob
   ```
   **Immediate Output on Bob's console at login:**
   ```text
   [ok] Connected successfully as bob.
   [Unread] Message from alice: Please read this when you log in tomorrow.
   ```
   The queued message was delivered automatically and marked read in SQLite.

---

### 6. Message History Retrieval & Deletion Test
1. In **Terminal 3 (Bob)**, retrieve conversation history with Alice:
   ```text
   > getmessages alice
   ```
   **Output:** Full chronological two-way history between Alice and Bob:
   ```text
   [2026-11-22 14:30:00] alice: Hello Bob, are you online?
   [2026-11-22 14:30:05] bob: Yes Alice, I am here!
   [2026-11-22 14:30:20] alice: Please read this when you log in tomorrow.
   ```
2. Delete the conversation:
   ```text
   > deletemessages alice
   ```
   **Output:**
   ```text
   All messages exchanged with 'alice' deleted successfully.
   ```
3. Verify deletion:
   ```text
   > getmessages alice
   ```
   **Output:**
   ```text
   No message history exchanged with alice.
   ```

---

### 7. Server Shutdown Broadcast Test
In **Terminal 1 (Server)**, press `Ctrl+C`:
```text
^C
[server] Shutting down... broadcasting notification to active clients.
[server] Clean shutdown completed successfully.
```
**Observe all connected client terminals:**
Each client immediately receives:
```text
Server shutting down...
```
and gracefully terminates back to shell prompt.

---

### 8. Run Automated Test Cases
Run the automated test suite:
```bash
make test
# Or: ./tests/run_tests.sh
```
All 8 automated unit tests pass successfully.
=======
## Wire protocol

Every message is exactly one 1,096-byte `Packet` (`include/protocol.h`), so the receiver always
knows where a message ends:

```text
| type u16 | status u16 | sender char[32] | recipient char[32] | payload_len u32 | payload char[1024] |
```

Integers are sent in network byte order. `send_packet`/`recv_packet` loop until the whole packet is
transferred (TCP may split it) and retry on `EINTR`. Received strings are always re-terminated and a
`payload_len` out of range is rejected.

| Client → Server | Fields used |
| :--- | :--- |
| `CMD_CONNECT` | sender = user name |
| `CMD_SEND_MSG` | recipient, payload = text |
| `CMD_GET_MSGS` / `CMD_DEL_MSGS` | recipient = other user |
| `CMD_GET_USERLIST`, `CMD_SHUTDOWN_CLIENT` | — |

| Server → Client | Meaning |
| :--- | :--- |
| `RESP_SUCCESS` / `RESP_ERROR` | Reply to a command (error carries a `StatusCode`) |
| `RESP_INFO` | Informational line (unread count, history header/footer) |
| `RESP_UNREAD` | One unread message, sent at login |
| `RESP_HISTORY` | One history line (one packet per message, so long histories are never cut off) |
| `RESP_USERLIST` | Online users |
| `MSG_REALTIME` | Message pushed to an online user |
| `SERVER_SHUTDOWN` | Broadcast `Server shutting down...` |

---

## Commands

| Command | Behaviour |
| :--- | :--- |
| `connect <server IP> <user Name>` | Logs in. The name must be in `config/users.txt`; otherwise the server rejects it, the client shows the reason and **exits**. A second login for a user who is already online is rejected the same way. On success, unread messages are shown. |
| `sendmessage <user> <message>` | Live delivery if `<user>` is online (`Message from <sender>: <text>`), otherwise stored and shown at their next login. Invalid user → error. |
| `getmessages <user>` | All messages exchanged with `<user>`, oldest first, with timestamps. Invalid user → error. |
| `deletemessages <user>` | Deletes all messages to/from `<user>` on the server and reports how many. Invalid user → error. |
| `getuserlist` | Users currently online. |
| `shutdown` | Disconnects and exits; the server removes the user from the online list. Ctrl+C does the same. |

**Server console** (type in the server terminal): `users` lists online users, `shutdown` stops the
server. Ctrl+C or `kill` (SIGTERM) also stop it. In every case the server broadcasts
`Server shutting down...`, every client prints it and exits, all worker threads are joined and the
database is closed.

---

## Concurrency and synchronization design

| Shared data | Protected by | Why |
| :--- | :--- | :--- |
| Online-user table (`username → Session`) | `SessionManager::mtx_` | Duplicate check and insert happen under one lock, so two simultaneous logins with the same name cannot both succeed. |
| Each client socket | `Session::send_mtx_` | Several threads can write to one client (its own worker, other users' workers forwarding messages, the shutdown broadcast). The lock keeps each packet whole on the stream. A `closed` flag under the same lock stops writes to an fd after it is released. |
| Online/offline delivery decision | `delivery_lock(user)` (one per user) | Held while a sender chooses "push live" or "store unread", and while that user logs in and receives unread messages. Without it, a message could be stored as unread just after the login check and not appear until the next login. |
| SQLite connection | `g_db_mtx` | Serializes all queries on the single connection. |
| Valid-user list | none needed | Loaded once before any thread starts, then read-only. |
| Socket set / worker threads | `ConnectionTracker` mutexes | Lets shutdown wake every blocked worker and `join()` it; no detached threads outlive the database. |
| stdout | console mutex | Keeps lines from different threads from interleaving. |

**Lock order:** `delivery_lock` → `SessionManager::mtx_` → `Session::send_mtx_`. No code path takes
them in the reverse order, so deadlock is impossible.

Unread messages are marked read only **after** they have been sent to the client, so a failed
delivery leaves them queued.

---

## Build and run

```bash
sudo apt-get install -y build-essential libsqlite3-dev   # Debian/Ubuntu

make                 # server, client and unit tests
make test            # unit tests + 5-client integration test
make clean
```

```bash
./bin/server [port] [db_path] [users_file]       # defaults: 8080 data/server.db config/users.txt
./bin/client [-p port] [<server IP> <user Name>] # or type "connect <server IP> <user Name>"
```

Valid users are `Rouchelle`, `Tanvi`, `Jitendra`, `Akshay` and `Prof.` (case-sensitive, and `Prof.`
includes the full stop); edit `config/users.txt` and restart
the server to change them. When clients run on other machines, use the server machine's IP address
and make sure the firewall allows the port (e.g. `sudo ufw allow 8080/tcp`).

---

## Tests

`make test` runs:

| Suite | What it checks |
| :--- | :--- |
| `test_protocol` | Field truncation, socket round trip, network byte order, reassembly of split packets, rejection of malformed frames and EOF. |
| `test_db` | Foreign keys, unread queue and marking, two-way history, delete scoped to a pair, 8 concurrent writer threads, persistence across reopen. |
| `test_user_registry` | File parsing, comments, invalid names, case sensitivity. |
| `test_session_manager` | Duplicate rejection, 8 threads racing to log in as the same user (exactly one wins), capacity limit, 6 threads writing to one socket without corrupting packets. |
| `test_client_commands` | Parsing and validation of every CLI command. |
| `integration_test.sh` | Real server + 5 concurrent clients: login, invalid and duplicate login, user list, live and concurrent messages, offline delivery, history, delete, client shutdown, SIGINT broadcast, persistence across restart, SIGTERM, case-sensitive names. 48 checks. |

The unit tests and the integration test also run clean under ThreadSanitizer:
```bash
make BUILD_DIR=/tmp/tsan BIN_DIR=/tmp/tsan_bin \
     CXXFLAGS="-std=c++17 -O1 -g -Iinclude -pthread -fsanitize=thread" \
     LDFLAGS="-pthread -fsanitize=thread" all
BIN=/tmp/tsan_bin ./tests/integration_test.sh
```

---

## Demonstration guide

1. **Start the server** (terminal 1): `./bin/server`
2. **Connect 5 clients** (terminals 2–6):
   `./bin/client 127.0.0.1 Rouchelle`, `... Tanvi`, `... Jitendra`, `... Akshay`, `... Prof.`
   (from another machine replace `127.0.0.1` with the server's IP). The server prints
   `User 'Rouchelle' connected ...` for each.
3. **User list**: in Rouchelle's terminal `getuserlist` → `Online users (5): Akshay Jitendra Prof. Rouchelle (you) Tanvi`.
4. **Invalid user**: `./bin/client 127.0.0.1 mallory` → `[login rejected] Invalid user 'mallory'...` and the client exits.
5. **Duplicate session**: `./bin/client 127.0.0.1 Rouchelle` while Rouchelle is online → rejected, client exits.
6. **Real-time messaging**: Rouchelle `sendmessage Tanvi Hello Tanvi` → Tanvi sees `Message from Rouchelle: Hello Tanvi`.
   Send from several clients at once to show concurrent handling.
7. **Client shutdown**: Prof. types `shutdown` → server logs `User 'Prof.' disconnected`; `getuserlist` no longer shows Prof.
8. **Offline messages**: Jitendra `sendmessage Prof. Please review our design` → `Prof. is offline...`.
   Start `./bin/client 127.0.0.1 Prof.` again → `You have 1 unread message(s):` followed by the message.
9. **History**: Tanvi `getmessages Rouchelle`; then `deletemessages Rouchelle`; then `getmessages Rouchelle` → `No messages exchanged with Rouchelle.`
10. **Server shutdown**: press Ctrl+C (or type `shutdown`) in the server terminal → every client prints
    `Server shutting down...` and exits.
11. **Run tests**: `make test`.
>>>>>>> origin/master
