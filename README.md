# TCP File Transfer (Client/Server) — C Socket Programming

A simple **TCP/IP client–server** project in C that demonstrates **request-based file transfer** over sockets.
The client requests a file by name, and the server sends the file contents over an established TCP connection.

## Files (only these 7)

* `tcps1.c` — **Single-connection** TCP server (accepts one client, transfers one file, then exits)
* `tcpscon.c` — **Concurrent** TCP server (handles multiple clients using **pthread threads**)
* `tcpc2.c` — TCP client (requests a source file and saves it locally)
* `example.txt` — sample file to request from the server
* `received_example.txt` — sample output file after transfer
* `server` — prebuilt server binary (**macOS ARM64 / Mach-O**)
* `client` — prebuilt client binary (**macOS ARM64 / Mach-O**)

> Note: The `server`/`client` binaries may not run on non-macOS or non-ARM64 machines. If they don’t work, compile from the `.c` files below.

---

## Build

### macOS / Linux (recommended)

```bash
# Client
gcc tcpc2.c -o client

# Single-connection server
gcc tcps1.c -o server_single

# Concurrent server (threads)
gcc tcpscon.c -o server_concurrent -pthread
```

---

## Run

### 1) Start the server (in the same folder as the file you want to serve)

Single-connection:

```bash
./server_single 5001
```

Concurrent (keeps running; Ctrl+C to stop):

```bash
./server_concurrent 5001
```

### 2) Run the client to request a file

```bash
./client 127.0.0.1 5001 example.txt received_example.txt
```

* `<ip of server>`: server IP (use `127.0.0.1` for local testing)
* `<port #>`: the port the server is listening on
* `<src_file>`: file name to request (must exist where the server is running)
* `<dest_file>`: local output filename on the client machine

---

## How it works (high level)

1. Client connects to the server over TCP.
2. Client sends the **requested filename**.
3. Server opens the file and streams bytes to the client.
4. Client writes received bytes into the destination file.

---

## Notes / Limitations

* The server expects the requested file path to be **relative to the server’s working directory**.
* `tcpscon.c` includes a small `sleep(2)` delay to make concurrency easier to observe during demos.
* Minimal error handling for “file not found” (server prints an error and closes the connection).

---
