# Multi-User Client-Server Messaging Application

A multi-threaded messaging system in **C++17 for Linux**. Clients connect to a central server over
TCP, chat in real time, and receive messages that were sent while they were offline. All chat data is
stored on the server in SQLite.

**Highlights:** thread-per-client server · `poll()` event loop · POSIX TCP sockets with fixed-size
framed packets · mutex-based synchronization · SQLite persistence · graceful `SIGINT`/`SIGTERM` shutdown.

---

## Features

- Log in with a pre-approved user name (duplicate sessions are rejected)
- Real-time delivery to online users, automatic queuing for offline users
- Message history per conversation, with deletion
- List of users currently online
- Graceful shutdown of both client and server (the server notifies every client)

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

Clients never talk to each other directly: every message goes through the server, and only the server
stores data.

**Message flow for `sendmessage Tanvi hi`:** Rouchelle's worker thread checks that Tanvi is a valid
user, then takes Tanvi's delivery lock. If Tanvi is online it pushes the message to her socket and
stores it as read; otherwise it stores it as unread for her next login. Finally it replies to Rouchelle.

---

## Project structure

```text
messaging-app/
├── config/users.txt        Valid users, one per line
├── include/                Headers
├── src/
│   ├── common/             Shared: protocol, sockets/framing, console output
│   ├── database/           SQLite message store
│   ├── server/             Accept loop, worker threads, commands, sessions, user registry
│   └── client/             CLI loop, command parsing, receiver thread
├── tests/                  Unit tests + 5-client integration test
├── docs/                   Design document and screenshots
└── Makefile
```

---

## Getting started

**Requirements:** `g++` with C++17, `make`, SQLite3 development files.

```bash
sudo apt-get install -y build-essential libsqlite3-dev   # Debian/Ubuntu
make                                                     # builds bin/server, bin/client and the tests
```

**Run**

```bash
./bin/server [port] [db_path] [users_file]        # defaults: 8080  data/server.db  config/users.txt
./bin/client [-p port] [<server IP> <user Name>]  # or type "connect <server IP> <user Name>" at the prompt
```

Valid users are `Rouchelle`, `Tanvi`, `Jitendra`, `Akshay` and `Prof.` (case-sensitive). Edit
`config/users.txt` and restart the server to change them. For clients on other machines, use the
server's IP address and allow the port through the firewall.

---

## Commands

| Command | What it does |
| :--- | :--- |
| `connect <server IP> <user Name>` | Log in. Unknown names and duplicate sessions are rejected and the client exits. Unread messages are shown on success. |
| `sendmessage <user> <message>` | Deliver live if `<user>` is online, otherwise store for their next login. |
| `getmessages <user>` | Show the full conversation with `<user>`, oldest first, with timestamps. |
| `deletemessages <user>` | Delete every message to/from `<user>` on the server. |
| `getuserlist` | List the users currently online. |
| `shutdown` | Disconnect and exit (Ctrl+C does the same). |

**Server console:** type `users` to list online users or `shutdown` to stop. Ctrl+C and `SIGTERM`
also stop it, and clients are notified in every case.

---

## Demo

The screenshots below come from a real run: one server and five clients on `127.0.0.1`.

### 1. Start the server

```bash
./bin/server
```

The server loads the valid users, opens the database and starts listening. Each client that connects
is logged.

![Server start](docs//start-server.png)

### 2. Connect clients and list who is online

```bash
./bin/client 127.0.0.1 Rouchelle      # repeat for Tanvi, Jitendra, Akshay and Prof.
```

```text
> getuserlist
```

![Login and user list](docs/getuserlist.png)

### 3. Invalid users and duplicate logins are rejected

```bash
./bin/client 127.0.0.1 mallory        # not in config/users.txt
./bin/client 127.0.0.1 Rouchelle      # already logged in
```

![Rejected logins](docs/cannotlogin.png)

### 4. Real-time messaging

```text
> sendmessage Tanvi Hello Tanvi, are you online?
```

The message appears instantly in Tanvi's terminal, and she can reply right away.

![Real-time messaging](docs/getmsg.png)

### 5. Offline delivery

Prof. disconnects with `shutdown`. While Prof. is offline, Jitendra sends a message. When Prof. logs
back in, the queued message is delivered.

![Offline delivery](docs/offlinemsg.png)

### 6. Message history and deletion

```text
> getmessages Rouchelle
> deletemessages Rouchelle
> getmessages Rouchelle
```

![History and deletion](docs/getuserlist.png)

### 7. Graceful server shutdown

Press Ctrl+C in the server terminal. The server broadcasts `Server shutting down...`, every client
exits, all worker threads are joined and the database is closed.

![Server shutdown](docs/shutdown.png)

---

## Wire protocol

Every message is exactly one **1,096-byte `Packet`** (`include/protocol.h`), so the receiver always
knows where a message ends. Integers use network byte order.

```text
| type u16 | status u16 | sender char[32] | recipient char[32] | payload_len u32 | payload char[1024] |
```

`send_packet` / `recv_packet` loop until the whole packet is transferred and retry on `EINTR`.
Received strings are always re-terminated, and an out-of-range `payload_len` is rejected.

| Client → Server | Server → Client |
| :--- | :--- |
| `CMD_CONNECT`, `CMD_SEND_MSG`, `CMD_GET_MSGS`, `CMD_DEL_MSGS`, `CMD_GET_USERLIST`, `CMD_SHUTDOWN_CLIENT` | `RESP_SUCCESS`, `RESP_ERROR`, `RESP_INFO`, `RESP_UNREAD`, `RESP_HISTORY`, `RESP_USERLIST`, `MSG_REALTIME`, `SERVER_SHUTDOWN` |

---

## Concurrency and synchronization

| Shared data | Protected by | Why |
| :--- | :--- | :--- |
| Online-user table | `SessionManager::mtx_` | The duplicate check and insert are one atomic step, so two simultaneous logins with the same name cannot both succeed. |
| Each client socket | `Session::send_mtx_` | Several threads may write to one client; the lock keeps each packet whole. |
| Online/offline delivery decision | per-user `delivery_lock` | A message is never stored as unread just after the user's login has already read their queue. |
| SQLite connection | `g_db_mtx` | One connection, one query at a time. |
| Worker threads and sockets | `ConnectionTracker` | Shutdown wakes every blocked worker and joins it. |
| Console output | console mutex | Lines from different threads don't interleave. |

**Lock order:** `delivery_lock` → `SessionManager::mtx_` → `Session::send_mtx_`, never the reverse, so
these locks cannot deadlock. Unread messages are marked read only **after** they reach the client.

---

## Tests

```bash
make test        # unit tests + 5-client integration test
```

Five unit-test suites (protocol, database, user registry, session manager, client commands) and an
integration test with a real server and 5 concurrent clients (48 checks).

![Test results](docs/passtest.png)
