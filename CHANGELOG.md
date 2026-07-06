# Changelog

All notable changes made throughout the development of the ICT374 Assignment 2 project are documented here.

---

## 2026-07-06

### Initial Repository Setup
- Created private GitHub repository.
- Added project README.
- Configured Git version control.
- Added `.gitignore` for generated files.

### Shell Improvements
- Added `MAX_COMMANDS` constant to support multiple commands in one input line.
- Added `error_file` field to `struct Command` for standard error redirection.
- Added support for `2>` error redirection.
- Added helper function `get_filename()` to reduce repeated redirection parsing.
- Added `is_operator()` to identify shell operators.
- Added `parse_operator()` to simplify command parsing.
- Refactored `parse_command()` for improved readability and maintainability.
- Added `redirect_streams()` to handle input, output and error redirection.
- Updated `execute_command()` to perform stream redirection before `execvp()`.
- Added background execution support using `&`.
- Added `SIGCHLD` handler to clean up completed background processes.
- Added `parse_line()` to support sequential command execution using `;`.
- Updated `main()` to process multiple commands from a single input line.
- Added comments to improve code readability and maintainability.
