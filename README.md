# Network Programming in C++ (CSS 432)

Programs from a university computer networks course, written in C++ against the raw POSIX sockets API (no networking libraries). They cover TCP and UDP sockets, an HTTP/1.1 server and client, reliable delivery over UDP, and how Ethernet switches and IPv6 routers forward traffic.

| # | Project | Topics |
|---|---|---|
| 1 | [TCP write performance](01-tcp-write-performance) | TCP sockets, pthreads, `write` vs. `writev`, timing |
| 2 | [HTTP server and client](02-http-server-and-client) | HTTP/1.1, multithreaded server, status codes, path security |
| 3 | [Reliable UDP](03-reliable-udp) | Stop-and-wait, sliding window, timeouts, retransmission |
| 4 | [Switch and router](04-switch-and-router) | Ethernet frames, MAC learning, IPv6, longest-prefix routing |
| 5 | [Aspire game server](05-aspire-game-server) | Team project: multiplayer server with `select()` *(unfinished)* |

## Build

Requires `g++` with C++17 on Linux or macOS.

```sh
make            # builds every program into bin/
make clean
```

---

## 1. TCP write performance

A client sends data to a multithreaded server in three ways and measures how long each takes:

1. **Multiple writes**: one `write()` call per buffer
2. **`writev()`**: all buffers in one scatter-gather call
3. **Single write**: one `write()` of a single large buffer

```sh
./bin/tcp-server <port> <repetitions>
./bin/tcp-client <port> <repetitions> <nbufs> <bufsize> <server-ip> <type 1-3>

# example on one machine
./bin/tcp-server 5001 1000 &
./bin/tcp-client 5001 1000 15 100 127.0.0.1 2
```

The server reads with one thread per connection and reports how many `read()` calls the data took. Results and analysis are in [`performance-evaluation.docx`](01-tcp-write-performance/performance-evaluation.docx). As buffers get smaller and more numerous, type 1's per-call overhead makes it the slowest by a wide margin.

## 2. HTTP server and client

**`http-server`** is a multithreaded HTTP/1.1 server on port 8080. It serves files from the folder it is started in, using one thread per connection.

| Request | Response |
|---|---|
| `GET /file.txt` for a file that exists | `200 OK` with the file contents |
| Malformed request line or missing `Host:` header | `400 Bad Request` |
| `secret.txt`, or a file the OS won't let it read | `401 Unauthorized` |
| A path into a subfolder or containing `..` | `403 Forbidden` |
| Anything else | `404 Not Found` |

Access rules are checked before the file system is touched, so requests like `GET /etc/passwd` or `GET /../file` cannot reach files outside the served folder.

**`http-retriever`** is a client that sends a `GET` request, prints the response headers, and saves the body to a local file named after the requested path. It exits with `0` on `200 OK` and `1` otherwise.

```sh
cd some/folder && /path/to/bin/http-server &
./bin/http-retriever localhost /index.txt 8080
```

## 3. Reliable UDP

UDP doesn't guarantee delivery, so this project builds reliability on top of it and compares strategies by sending 20,000 messages:

1. **Unreliable**: plain UDP, no acknowledgements
2. **Stop-and-wait**: send one message, wait for its ACK, and retransmit on a 1.5 ms timeout
3. **Sliding window**: up to *N* unacknowledged messages in flight, for window sizes 1–30
4. **Sliding window with packet loss**: the server drops 0–10% of packets on purpose

```sh
./bin/reliable-udp                 # on the server machine
./bin/reliable-udp <server-host>   # on the client machine, then pick the same test number on both
```

The sliding window is far faster than stop-and-wait and needs fewer retransmissions. Measurements and analysis are in [`documentation-and-performance.docx`](03-reliable-udp/documentation-and-performance.docx).

## 4. Switch and router

A simulation of layer-2 and layer-3 forwarding:

- **Ethernet switch**: learns which interface each MAC address lives on from incoming frames. It forwards to the known interface, or floods to every interface except the incoming one when the destination is unknown.
- **IPv6 router**: matches each packet's destination against a routing table using longest-prefix match, decrements the hop limit, and drops packets whose hop limit runs out.

```sh
./bin/switch-router-demo
```

```
The frame from ff:ff:ff:ff:00:01 to 00:80:0f:02:26:92 was switched onto all interfaces except 0.
The frame from ff:ff:ff:ff:00:03 to ff:ff:ff:ff:00:01 was switched onto the interface 0.
...
The packet from 0000:04d2:...:860c to 0000:0001:...:0002 was routed on interface 2
The packet from 0000:2aeb:...:0000 was dropped due to hoplimit expiration
```

## 5. Aspire game server (team project, unfinished)

A multiplayer turn-based game backend. A single-threaded TCP server uses `select()` to handle several clients at once, with a ready-up lobby and a compact text protocol for attacks, blocks and monster state. The original game client was built in Unity by teammates. As [`discussion.docx`](05-aspire-game-server/discussion.docx) explains, the project was not finished: turn order and some game messages were never implemented.

```sh
./bin/aspire-server <max-clients>
./bin/aspire-client          # connects to the server on port 10743
```
