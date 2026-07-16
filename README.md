# ICT374 Assignment 2

Design and implementation of a Unix shell and a client-server remote shell system in C for ICT374 Operating Systems.

---

# Project Overview

This project consists of two parts.

## Part A – Simple Unix Shell

Part A implements a custom Unix shell that supports:

- External command execution
- Built-in commands (`prompt`, `pwd`, `cd`, `history`, `exit`)
- Wildcard expansion (`*`, `?`)
- Quoted strings and escaped characters
- Standard input, output and error redirection (`<`, `>`, `2>`)
- Sequential command execution (`;`)
- Background execution (`&`)
- Shell pipelines (`|`)
- Command history (`history`, `!!`, `!n`, `!string`)
- Up Arrow and Down Arrow history navigation
- Environment inheritance
- Signal handling (`Ctrl+C`, `Ctrl+\`, `Ctrl+Z`)

---

## Part B – Remote Shell

Part B extends the custom Unix shell into a client-server application that allows users to remotely execute the Part A shell over a TCP connection.

Features include:

- TCP client-server architecture
- Remote execution of the custom shell
- Username and password authentication
- Configurable hostname and port
- Reliable TCP communication
- Multiple concurrent client support
- Shared communication protocol
- Interactive remote shell session

---

# Repository Structure

| File | Description |
|------|-------------|
| `README.md` | Project overview, compilation and execution instructions. |
| `CHANGELOG.md` | Development history and implemented features. |
| `.gitignore` | Files excluded from version control. |
| `Makefile` | Compiles the project and removes generated binaries. |
| `shell.c` | Part A custom Unix shell implementation. |
| `server.c` | Remote shell server implementation. |
| `client.c` | Remote shell client implementation. |
| `protocol.c` | Reliable TCP communication helper functions. |
| `protocol.h` | Shared communication protocol definitions. |
| `auth.c` | User authentication implementation. |
| `auth.h` | Authentication function declarations. |
| `users.txt` | Username and password database used by the server. |

---

# Compilation

Compile the project using:

```bash
make
```

The following executables will be generated:

```text
shell
server
client
```

To remove all compiled executables:

```bash
make clean
```

---

# Running Part A

Start the custom shell:

```bash
./shell
```

Example:

```text
%> pwd
%> ls
%> history
%> exit
```

---

# Running Part B

## Step 1 – Start the server

Navigate to the project directory and start the server:

```bash
./server
```

The server listens on the default port:

```text
34582
```

Alternatively, specify a different port:

```bash
./server <port>
```

Example:

```bash
./server 4000
```

---

## Step 2 – Connect the client

Open a second terminal and connect to the server.

Use the default configuration:

```bash
./client
```

Or specify a hostname/IP address and port:

```bash
./client <hostname> <port>
```

Examples:

```bash
./client localhost 34582

./client 192.168.1.100 34582
```

---

## Step 3 – Authenticate

Enter a valid username and password when prompted.

Default test account:

```text
Username: test
Password: test
```

After successful authentication, the remote shell session will begin.

---

# Example Remote Session

```text
Connected to server.

Username: test
Password: test

SUCCESS
Authenticated.

%> pwd
/home/student/accounts/34582182/PartB

%> whoami
34582182

%> echo hello | wc -w
1

%> history

%> exit
```

---

# Notes

- Start the server before connecting the client.
- Execute the server from the project directory so it can locate:
  - `shell`
  - `users.txt`
- The default server address is:

```text
127.0.0.1
```

- The default server port is:

```text
34582
```

- Multiple clients may connect to the server simultaneously.
- The remote shell executes the same shell implementation developed in Part A.

---

# Known Limitation

The remote shell communicates over a standard TCP socket rather than a pseudo-terminal (PTY). As a result, terminal-generated signals such as `Ctrl+C`, `Ctrl+\` and `Ctrl+Z` are not forwarded to the remote shell exactly as they behave in a local terminal or SSH session. This limitation does not affect the required functionality of the assignment.

---

# Changelog

Development milestones, implemented features and code refinements are documented in:

```text
CHANGELOG.md
```

---

# Team Members

- Fernando Kirsten Mae Chan
- Narayanasamy Senthilkumar Mamadhaeysri

---

*This repository was developed for ICT374 Assignment 2 – Operating Systems.*
