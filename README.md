# ICT374Assignment2

ICT374 Assignment 2 – Design and implementation of a Unix shell and a client-server remote shell system in C.

## Project Overview

This project consists of two parts that together implement a Unix shell and a client-server remote shell system in C.

# Part A – Simple Unix Shell

Design and implement a Unix shell that supports:

- Simple command execution
- Built-in commands (`prompt`, `pwd`, `cd`, `history`, `exit`)
- Wildcard expansion (`*`, `?`)
- Quoted strings and escaped characters
- Standard input, output and error redirection (`<`, `>`, `2>`)
- Shell pipelines (`|`)
- Background execution (`&`)
- Sequential execution (`;`)
- Command history (`history`, `!!`, `!n`, `!string`)
- Up Arrow and Down Arrow history navigation
- Environment inheritance
- Signal handling (`Ctrl+C`, `Ctrl+\`, `Ctrl+Z`)

### Part B – Remote Shell

Design and implement a client-server application that enables remote shell sessions over a network.

The implementation includes:

- Client and server programs
- Custom communication protocol
- User authentication
- Support for multiple concurrent clients
- Remote command execution using the shell developed in Part A

## Repository Structure

| File | Description |
|------|-------------|
| `README.md` | Project overview, repository information and build instructions. |
| `CHANGELOG.md` | Records development milestones and implemented features throughout the project. |
| `.gitignore` | Specifies files and directories excluded from version control. |
| `Makefile` | Automates project compilation and cleanup using the `make` utility. |
| `shell.c` | Main source file containing the Part A shell implementation. |
| *(Additional source, header and project files)* | Added as the project develops. |

---

## Build

Compile the shell using:

```bash
make
```

---

## Run

Execute the shell using:

```bash
./shell
```

---

## Changelog

Development milestones, implemented features and code refinements are documented in `CHANGELOG.md`.

---

## Repository Purpose

This repository is used for:

- Source code management
- Version control
- Team collaboration
- Assignment development
- Documentation and testing

---

## Team Members

- Fernando Kirsten Mae Chan
- Narayanasamy Senthilkumar Mamadhaeysri

---

*This is a private repository created for ICT374 Assignment 2.*
