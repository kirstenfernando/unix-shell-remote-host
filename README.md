# Custom Unix Shell and Remote Host Interaction System

> A Unix command shell written from scratch in C, extended into an authenticated client-server system for running the shell on a remote machine (similar to Telnet).

| | |
|---|---|
| **Unit** | ICT374 Operating Systems and Systems Programming, Assignment 2 |
| **Institution** | Murdoch University, at Kaplan Higher Education Academy, Singapore |
| **Team** | Pair project with Narayanasamy Senthilkumar Mamadhaeysri |
| **My contribution** | **65%**, as agreed and declared in the submission |
| **Submitted** | 25 July 2026 |
| **Technology** | C, POSIX system calls, TCP sockets, GCC, GNU Make, Git/GitHub, Ubuntu Linux |
| **Size** | About 3,000 lines of C across 7 source files |

---

## 1. Overview

**Part A: custom Unix shell.** This shell works like a simplified bash and was built without relying on an existing shell. It supports:

- running external programs, plus the built-in commands `prompt`, `pwd`, `cd`, `history` and `exit`
- wildcard expansion (`*`, `?`), quoted strings and escaped characters
- input, output and error redirection (`<`, `>`, `2>`)
- sequential (`;`), background (`&`) and pipelined (`|`) execution, including background pipelines
- command history (`history`, `!!`, `!n`, `!string`) and navigation with the up and down arrow keys
- signal handling (Ctrl+C, Ctrl+\, Ctrl+Z) and cleanup of finished background processes, so no "zombie" processes are left behind

**Part B: remote shell.** A client and server that give authenticated remote access to the Part A shell over TCP:

- **Authentication** with a username and password, checked against a credentials file
- **Multiple clients at once.** Each authenticated client gets its own shell process.
- **Protocol first.** The team specified a platform-independent communication protocol before implementing the client and server, and documented its message format, content and sequence.
- **Configurable** hostname and port (default port 34582), with reliable message delivery over TCP

## 2. How we worked

- **Version control:** a private GitHub repository, with clear, incremental commits
- **Change tracking:** a `CHANGELOG.md` that records 11 versions, from v0.1.0 (repository setup) through redirection, pipelines, wildcards and history to v1.0.5 (signal-handling refinements)
- **Testing:** the report contains **19 documented test cases for Part A**, from compilation and simple commands to complex command lines that combine pipelines and redirection. It also has screenshot evidence for Part B authentication (successful and failed logins), remote command execution and multiple concurrent clients.
- **Reflection:** the report covers the design approach, major technical decisions, strengths, current limitations and future improvements for each part

## 3. Known limitations

- The remote shell uses a standard TCP socket rather than a pseudo-terminal (PTY). As a result, keyboard signals such as Ctrl+C are not forwarded to the remote shell the way they would be over SSH.
- Passwords are stored in a plain-text file, which is suitable for the assignment but not for production use.

The report discusses these and other limitations, along with possible improvements.

## 4. Folder contents

```
unix-shell-remote-host/
├── README.md
├── Question paper - ICT374 Assignment 2.pdf    The assignment brief
├── Project report.pdf                          ← start here: our 66-page submitted report
├── Code/
│   ├── PartA/        shell.c, Makefile
│   ├── PartB/        shell.c, server.c, client.c, protocol.c/.h, auth.c/.h, users.txt, Makefile
│   ├── test_resources/                         Test files provided by the unit
│   ├── README.md                               Original project README (build and usage details)
│   └── CHANGELOG.md                            Development history
└── Marking guides/                             Marking rubric and lecturer's implementation note
```

## 5. Building and running

**Requirements:** Linux, macOS or Windows Subsystem for Linux (WSL), with `gcc` and `make`.

**Part A**

```bash
cd Code/PartA
make
./shell
```

**Part B** (open two terminals)

```bash
cd Code/PartB
make
./server              # terminal 1 (optionally: ./server <port>)
./client localhost    # terminal 2 (optionally: ./client <host> <port>)
```

Log in with an account from `users.txt`. The test account is `test` / `test`.

**Verified on 4 December 2026:** both parts compile without errors, and the Part A shell correctly runs commands, pipelines and wildcard expansion.
