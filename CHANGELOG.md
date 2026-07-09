# Changelog

Major development milestones and implemented features for the ICT374 Assignment 2 project.

---

## v0.1.0 — Repository Setup

### Added

- Created private GitHub repository.
- Added `README.md` with project overview and build instructions.
- Added `CHANGELOG.md` to document project development.
- Configured Git version control.
- Added `.gitignore` for generated files.

---

## v0.2.0 — Redirection, Background and Sequential Execution

### Added

- `MAX_COMMANDS` constant to support multiple commands in one input line.
- `error_file` field to `struct Command`.
- Support for standard error redirection (`2>`).
- `redirect_streams()` to handle standard input, output and error redirection.
- Background execution using `&`.
- `SIGCHLD` handler to clean up completed background child processes.
- Added `parse_line()` to parse multiple commands separated by `;` and `|`.

### Changed

- Added `get_filename()` to simplify redirection parsing.
- Added `is_operator()` to identify shell operators.
- Added `parse_operator()` to separate operator handling from `parse_command()`.
- Refactored `parse_command()` for improved readability and maintainability.
- Updated `execute_command()` to perform stream redirection before `execvp()`.
- Updated `main()` to process multiple commands from a single input line.
- Added comments describing constants, structures and major functions.

---

## v0.3.0 — Pipeline Execution

### Added

- Added support for multi-stage command pipelines using the `|` operator.
- `execute_pipeline()` for multi-process pipeline execution.
- `execute_commands()` to centralise command execution.
- Support for multi-stage shell pipelines.

### Changed

- Updated `is_operator()` to recognise the pipeline operator.
- Updated `parse_operator()` to process pipeline operators.
- Extended `parse_line()` to support pipeline-separated commands.
- Refactored `main()` to delegate command execution through `execute_commands()`.
- Improved command execution flow and code organisation.

---

## v0.4.0 — Wildcard Support

### Added

- Added support for wildcard matching using the `glob()` library.
- Added `expand_wildcards()` to process arguments containing `*` or `?`.
- Added support for commands such as `ls *.c` and other filename pattern matching.

### Changed

- Updated external command execution to expand wildcard arguments before calling `execvp()`.
- Updated pipeline execution to correctly handle wildcard arguments within piped commands.
- Improved argument processing after wildcard matching.

---

## v0.5.0 — Command History

### Added

- Added `add_history()` to store previously executed commands.
- Added `show_history()` to display the command history using the `history` built-in command.
- Added support for storing up to `MAX_HISTORY` commands.
- Added automatic removal of the oldest command when the history buffer reaches its maximum capacity.
- Added `MAX_HISTORY` constant to define the maximum number of stored history commands.

### Changed

- Updated the shell to record each valid command entered by the user.
- Integrated the `history` built-in command into the shell's command execution flow.

---

## v1.0.0 — Complete Part A Shell Implementation 

First complete implementation of the Part A shell. This release completes all required functionality specified for Part A.

### Added

- Added support for recalling the last command using `!!`.
- Added support for recalling a command by history number using `!n`.
- Added support for recalling the most recent command matching a prefix using `!string`.
- Added `recall_history()` to copy a selected history command back into the input line.
- Added `recall_last_command()` for `!!` command recall.
- Added `recall_number_command()` for numbered history recall.
- Added `recall_prefix_command()` for prefix-based history recall.
- Added `read_line()` to support character-by-character terminal input and command history navigation.
- Added Up Arrow and Down Arrow navigation through command history.
- Added Backspace handling while typing commands.
- Added support for quoted strings using single (`''`) and double (`""`) quotation marks.
- Added support for escaped characters using the backslash (`\`) escape character.
- Added helper functions `process_token()`, `check_redirect_error()` and `is_whitespace()` to improve parser modularity, cohesion and reduce duplicated logic.
- Added signal handling for `Ctrl+C`, `Ctrl+\` and `Ctrl+Z` to prevent the shell from terminating unexpectedly.
- Added a `Makefile` to simplify project compilation.
- Added the `all` target to build the shell executable.
- Added the `clean` target to remove the executable and object files.
- Defined compiler configuration using `CC`, `CFLAGS`, `TARGET` and `SRC`.

### Changed

- Updated `main()` to process recalled history commands before parsing.
- Updated the shell loop to use `read_line()` instead of `fgets()`.
- Updated terminal input handling using the `termios` library to support character-by-character input.
- Refactored command parsing to support quoted strings and escaped characters.
- Replaced redirect state magic numbers with the `RedirectState` enumeration.
- Refactored parser logic to improve cohesion by separating token parsing from token processing.
- Improved signal handling to correctly recover from interrupted system calls (`EINTR`).
- Improved command history integration with the shell prompt.
- Improved overall parser readability and maintainability without changing its behaviour.

---

## v1.0.1 – Code Refactoring and Parser Optimisation

### Removed
- Removed unused parser functions `is_operator()`, `parse_operator()` and `get_filename()` after parser refactoring.

### Changed
- Reorganised header files, constants, data structures and function prototypes for improved readability.
- Reordered functions into logical sections to improve maintainability.
- Standardised comments and formatting throughout the source code.
- Refactored `parse_line()` to correctly separate background commands (`&`) from subsequent commands.
- Improved overall parser structure, readability and maintainability without changing the shell's functionality.
## v1.0.2 – Signal Handling Improvements

### Changed

- Replaced `signal()` with `sigaction()` for more reliable POSIX signal handling.
- Updated signal registration for `SIGCHLD`, `SIGINT`, `SIGQUIT` and `SIGTSTP`.
- Added `SA_RESTART` to automatically resume interrupted system calls after signal handling.
- Added `SA_NOCLDSTOP` for `SIGCHLD` to ignore notifications from stopped child processes.
- Updated the default shell prompt from `shell` to `%` to match the assignment specification.
- Increased `MAX_ARGS` to support at least 1000 command-line arguments as required by the assignment.

---

## v1.0.3 – Tokenisation and Parser Improvements

### Changed

- Updated `parse_line()` to correctly recognise escaped (`\`) and quoted shell operators during command parsing.
- Improved tokenisation so escaped shell operators such as `\&`, `\|` and `\;` are treated as normal characters rather than command separators.
- Improved parsing of quoted strings containing shell operators.
- Increased `MAX_LINE` from 1024 to 8192 to better support longer command lines and larger numbers of command-line arguments.
- Re-tested command parsing to ensure compatibility with pipelines, background execution, sequential execution and I/O redirection after parser updates.

---

## v1.0.4 – Background Pipeline Support

### Changed

- Updated pipeline execution to support running an entire pipeline as a background job.
- Modified `execute_pipeline()` to avoid waiting for pipeline child processes when the final command in the pipeline is followed by `&`.
- Stored pipeline child process IDs to allow foreground pipelines to be waited for explicitly.
- Re-tested background pipelines, foreground pipelines, sequential execution and background execution after the update.

---

## v1.0.5 – Interactive Signal Handling Refinement

### Added

- Added `foreground_running` state tracking to distinguish between the shell waiting for foreground processes and displaying the interactive prompt.

### Changed

- Updated interactive signal handling to suppress duplicate shell prompts when foreground processes are interrupted using `Ctrl+C`, `Ctrl+\` or `Ctrl+Z`.
- Updated foreground command execution to notify the signal handler while waiting for child processes.
- Updated foreground pipeline execution to maintain consistent interactive signal behaviour across multi-stage pipelines.
- Improved the overall user experience by ensuring the shell prompt is displayed only once after interrupted foreground execution.
