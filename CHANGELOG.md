# Changelog

All notable changes made throughout the development of the ICT374 Assignment 2 project are documented here.

---

## 2026-07-06

### Initial Repository Setup

- Created private GitHub repository.
- Added `README.md`.
- Configured Git version control.
- Added `.gitignore` for generated files.

### Parser and Command Structure

- Added `MAX_COMMANDS` to support multiple commands in one input line.
- Added `get_filename()` to reduce repeated redirection parsing.
- Added `is_operator()` to identify shell operators.
- Added `parse_operator()` to separate operator handling from `parse_command()`.
- Refactored `parse_command()` for readability.

### Redirection

- Added `error_file` to `struct Command`.
- Added support for standard error redirection using `2>`.
- Added `redirect_streams()` for `<`, `>` and `2>` handling.
- Updated `execute_command()` to call `redirect_streams()` before `execvp()`.

### Background and Sequential Execution

- Added background execution using `&`.
- Added `SIGCHLD` handler to clean up background child processes.
- Added `parse_line()` to split input lines by `;`.
- Updated `main()` to process multiple commands from one input line.

### Pipeline Support

- Added support for the pipe operator `|`.
- Added `execute_pipeline()` for pipeline execution.
- Used `pipe()`, `dup2()` and `close()` to connect commands.
- Added `execute_commands()` to manage normal commands and pipelines.
- Refactored `main()` to keep execution logic in helper functions.
