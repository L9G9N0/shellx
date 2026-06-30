# ShellX Project Structure

This document outlines the codebase layout, module boundaries, and file organization of the ShellX environment.

---

## 1. Directory Tree Overview

```
shellx/
├── commands/             # standalone external utility sources and binaries
│   ├── cat.c             # Custom implementation of "cat" command
│   ├── date.c            # Custom implementation of "date" command
│   ├── file.txt          # Shared sample file for tests
│   ├── ls.c              # Custom implementation of "ls" command
│   ├── mkdir.c           # Custom implementation of "mkdir" command
│   └── rm.c              # Custom implementation of "rm" command
├── docs/                 # Documentation resources
│   ├── bugs.md           # Bug tracking log
│   └── design.md         # Text flow diagram of the shell design
├── experiments/          # Sandbox files for OS concept validation
│   ├── fork_01.c         # Process creation verification script
│   ├── fork_02.c         # Memory address isolation experiment
│   ├── thread_01.c       # Pthread creation verification script
│   ├── thread_02.c       # Process ID vs. Thread ID shared-space verification
│   └── thread_03.c       # Thread global segment variable modification demo
├── include/              # Header files (declarations)
│   ├── builtin.h         # Builtin command declarations
│   ├── dispatcher.h      # Command router declaration
│   ├── parser.h          # Parsing function declarations
│   ├── shell.h           # Main shell loop declaration
│   └── thread.h          # Pthread caller declaration
├── notes/                # Theoretical Operating Systems reference notes
│   ├── linux.md          # UNIX/Linux fundamentals log
│   ├── process.md        # Process states study log
│   ├── shell.md          # Shell architecture overview
│   └── system_calls.md   # fork(), wait(), exec() syntax reference
├── research/             # Development reference files
│   ├──  daily_log.md     # Daily development diary
│   ├── questions.md      # Edge case questions log
│   └── references.md     # System call manual citations
├── src/                  # Core ShellX implementation sources
│   ├── builtin.c         # Builtin commands (cd, pwd, echo, clear) logic
│   ├── dispatcher.c      # Command routing and process/thread executors
│   ├── main.c            # Application entrypoint
│   ├── parser.c          # Tokenizer using strtok_r
│   ├── shell.c           # Shell main interactive prompt loop
│   └── thread.c          # Thread runner using pthread API
├── .gitignore            # Version control exclusions
├── Makefile              # Build automation script
└── t1.txt                # Root-level validation text file
```

---

## 2. Directory Boundaries & Decoupling

The ShellX layout isolates code components to ensure clean module boundaries:

### 2.1 Core Source Code (`src/` and `include/`)
Contains the implementation of the main ShellX command interpreter:
- **`main.c`**: Entry point that starts the shell loop.
- **`shell.c` / `shell.h`**: Manages the prompt display, reads stdin, and controls loop execution.
- **`parser.c` / `parser.h`**: Implements the string parsing and argument tokenization.
- **`dispatcher.c` / `dispatcher.h`**: Implements command validation and execution routing.
- **`builtin.c` / `builtin.h`**: Contains the logic for internal commands.
- **`thread.c` / `thread.h`**: Implements the POSIX thread execution wrapper.

### 2.2 External Commands Sandbox (`commands/`)
Maintains source code for utility commands. These are compiled into independent binaries and stored within the same directory. The shell accesses these utilities directly via `./commands/<command_name>` rather than looking up global system binaries, keeping execution sandboxed.

### 2.3 OS Concept Validation Sandbox (`experiments/`)
Standalone experimental programs created to verify core OS behaviors (such as virtual memory isolation and thread memory sharing) before they were integrated into the shell. These experiments are isolated from the main compilation targets.

### 2.4 Notes and Research (`notes/` and `research/`)
Contains theoretical study notes, references, and logs. This provides developer documentation to help understand the operating system systems programming interfaces used in the project.
