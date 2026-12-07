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
- Remote execution of the Part A shell
- Username and password authentication
- Configurable hostname and port
- Reliable TCP communication
- Multiple concurrent client support
- Shared communication protocol
- Interactive remote shell session

---

# Repository Structure

```text
Assignment2
│
├── Assignment2.pdf
├── README.md
├── CHANGELOG.md
├── .gitignore
│
├── PartA
│   ├── shell.c
│   ├── Makefile
│   └── ...
│
├── PartB
│   ├── shell.c
│   ├── server.c
│   ├── client.c
│   ├── auth.c
│   ├── auth.h
│   ├── protocol.c
│   ├── protocol.h
│   ├── users.txt
│   ├── Makefile
│   └── ...
│
├── tests
└── test_resources
```

The project is organised into two main directories:

- **PartA** contains the custom Unix shell implementation and supporting files.
- **PartB** contains the client-server remote shell implementation, authentication system, communication protocol and supporting files.
- The root directory contains the project documentation, changelog and assignment report.

---

# Requirements

The project was developed and tested on Linux using:

- GCC
- GNU Make
- POSIX-compliant operating system (Ubuntu Linux)

---

# Compilation

## Part A

Navigate to the Part A directory and compile the shell:

```bash
cd PartA
make
```

Run the shell:

```bash
./shell
```

To remove compiled files:

```bash
make clean
```

---

## Part B

Navigate to the Part B directory and compile the remote shell:

```bash
cd PartB
make
```

The following executables will be generated:

```text
shell
server
client
```

To remove compiled files:

```bash
make clean
```

---

# Running Part A

Start the custom Unix shell:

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

## Step 1 – Start the Server

Navigate to the Part B directory and start the server.

Use the default port:

```bash
./server
```

Or specify a different port:

```bash
./server <port>
```

Example:

```bash
./server 4000
```

---

## Step 2 – Connect the Client

Open another terminal and connect to the server.

```bash
./client <hostname> <port>
```

Examples:

```bash
./client localhost 34582

./client eris 34582
```

---

## Step 3 – Authenticate

Enter a valid username and password when prompted.

Default test account:

```text
Username: test
Password: test
```

After successful authentication, the client will connect to the remote shell.

---

# Notes

- Start the server before connecting the client.
- Execute the server from the Part B directory so it can locate:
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
- After successful authentication, the server launches a remote shell based on the Part A shell implementation to process all remote commands.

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
