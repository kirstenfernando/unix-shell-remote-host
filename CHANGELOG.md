# Changelog

All notable changes made throughout the development of the ICT374 Assignment 2 project are documented here.

---

## 2026-07-06

### Initial Repository Setup

- Created private GitHub repository.
- Added `README.md` with project overview, build instructions and repository information.
- Configured Git version control.
- Added `.gitignore` to exclude generated executables and temporary files.

---

### Parser and Command Structure

- Added `MAX_COMMANDS` constant to support multiple commands in a single input line.
- Added helper function `get_filename()` to simplify redirection parsing.
- Added `is_operator()` to identify shell operators.
- Added `parse_operator()` to separate operator handling from command parsing.
- Refactored `parse_command()` for improved readability and maintainability.
- Added comments describing constants, structures and major functions.

---

### Input/Output Redirection

- Added `error_file` field to `struct Command` for standard error redirection.
- Added support for standard error redirection (`2>`).
- Added `redirect_streams()` to handle input, output and error redirection.
- Updated `execute_command()` to perform stream redirection before calling `execvp()`.

---

### Background and Sequential Execution

- Added background execution support using `&`.
- Added `SIGCHLD` handler to clean up completed background child processes.
- Added `parse_line()` to support sequential command execution using `;`.
- Updated `main()` to process multiple commands from a single input line.

---

### Pipeline Support

- Updated `is_operator()` to recognise the pipeline operator (`|`).
- Updated `parse_operator()` to process pipeline operators.
- Extended `parse_line()` to support pipeline-separated commands.
- Added `execute_pipeline()` to execute commands connected by pipes.
- Implemented inter-process communication using `pipe()`, `dup2()` and `close()`.
- Added support for multi-stage pipelines.
- Added `execute_commands()` to centralise command execution.
- Refactored `main()` to delegate command execution to dedicated helper functions.
