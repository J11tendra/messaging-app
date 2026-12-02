# Multi-User Client-Server Messaging Application

![Alt text describing the GIF](docs/banner.gif)


A multi-threaded messaging system in **C++17 for Linux**. Clients chat in real time through a central TCP server; messages sent to offline users are stored in SQLite and delivered at their next login.

---

## Features

- Login with a pre-approved user name (duplicate sessions rejected)
- Real-time delivery, with offline queuing
- Message history and deletion
- Online user list
- Graceful shutdown of clients and server


---


**Design:** thread-per-client server with a `poll()` loop · TCP sockets with fixed-size 1,096-byte packets · mutex-protected sessions and database · `SIGINT`/`SIGTERM` handled via the self-pipe trick. Clients never talk to each other; everything is routed through the server.

---

## Getting started

bash

```bash
sudo apt-get install -y build-essential libsqlite3-dev   # Debian/Ubuntu
make                                                     # builds bin/server and bin/client

./bin/server [port] [db_path] [users_file]        # defaults: 8080  data/server.db  config/users.txt
./bin/client [-p port] [<server IP> <user Name>]
```

Valid users (case-sensitive) are listed in `config/users.txt`: `Rouchelle`, `Tanvi`, `Jitendra`, `Akshay`, `Prof.`

---

## Commands

|Command|Description|
|---|---|
|`connect <server IP> <user Name>`|Log in and show unread messages|
|`sendmessage <user> <message>`|Send live, or store if the user is offline|
|`getmessages <user>`|Show the conversation with `<user>`|
|`deletemessages <user>`|Delete the conversation with `<user>`|
|`getuserlist`|List online users|
|`shutdown`|Disconnect and exit|

Server console: `users`, `shutdown`. Ctrl+C also shuts the server down and notifies all clients.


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
