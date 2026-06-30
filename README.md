# ShellX

> A modular, POSIX-compliant UNIX/Linux shell environment demonstrating process architecture, low-level system call dispatch, thread-based concurrency, and virtual memory isolation.

---

## Badges

[![C Version](https://img.shields.io/badge/C-C99-00599C.svg?style=for-the-badge&logo=c&logoColor=white)](https://en.cppreference.com/)
[![OS Compatibility](https://img.shields.io/badge/OS-Linux%20%2F%20macOS-E24A35.svg?style=for-the-badge&logo=linux&logoColor=white)](https://www.gnu.org/)
[![Compiler](https://img.shields.io/badge/Compiler-GCC%20%2F%20Clang-8A2BE2.svg?style=for-the-badge)](https://gcc.gnu.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg?style=for-the-badge)](LICENSE)

---

## Table of Contents

1. [Project Overview](#project-overview)
2. [Key Features](#key-features)
3. [Architecture & Data Flow](#architecture--data-flow)
   - [High-Level System Design](#high-level-system-design)
   - [Process Execution Flow (Fork/Exec)](#process-execution-flow-forkexec)
   - [Thread Execution Flow (&t Mode)](#thread-execution-flow-t-mode)
   - [Request Lifecycle](#request-lifecycle)
4. [Folder Structure](#folder-structure)
5. [Technology Stack](#technology-stack)
6. [Local Development & Build Instructions](#local-development--build-instructions)
7. [API & Function Overview](#api--function-overview)
8. [Security Model & Corner Case Defense](#security-model--corner-case-defense)
9. [Performance Optimizations](#performance-optimizations)
10. [Product Showcase](#product-showcase)
11. [Engineering Journey](#engineering-journey)
12. [Development Timeline](#development-timeline)
13. [Testing Strategy](#testing-strategy)
14. [Contributing & Code Style](#contributing--code-style)
15. [Support & Maintainers](#support--maintainers)
16. [License](#license)

---

## Project Overview

### Problem Statement
Modern operating systems hide execution and process boundaries behind high-level programming languages and framework wrappers. This abstraction makes it difficult to understand the first principles of system programming—such as how shell environments manage standard streams, fork execution contexts, synchronize address spaces, and isolate threads. 

### Why ShellX Exists
**ShellX** was engineered as a low-level systems programming project to bridge the gap between academic theory and practical implementation of Unix shells. Developed for the *Operating Systems (Monsoon 2022)* course under Professor Arani Bhattacharya and Prerna Tyagi, ShellX implements:
1. A custom process-driven command loop utilizing classic POSIX system calls (`fork`, `exec`, and `wait`).
2. An alternative multithreaded command dispatch layer utilizing POSIX threads (`pthread_create`, `pthread_join`) and `system()` calls, triggered via the suffix `&t`.
3. A set of custom external system programs (such as `ls`, `cat`, `date`, `mkdir`, and `rm`) to demonstrate execution boundaries.

---

## Key Features

- **Split Execution Engine**: Features dual-mode execution. Launches processes via `fork`/`exec` for normal commands and spins lightweight POSIX threads for commands utilizing the `&t` suffix.
- **Zero-Allocation Tokenizer**: Employs `strtok_r` to parse command-line arguments in-place, eliminating dynamic heap reallocation overhead during parsing.
- **Graceful Corner Case Defense**: Safeguards shell execution against terminal buffer overruns, empty inputs, null pointers, and excessive argument bounds.
- **Custom External Executables**: Features sandboxed external binaries in C to replicate Unix utility behaviors (`cat`, `ls`, `rm`, `date`, `mkdir`) using raw file descriptor I/O and stat queries.
- **Thread Shared Memory Experiments**: Includes a suite of verification test beds in the `experiments/` directory to document virtual vs. physical address structures under fork and threads.

---

## Architecture & Data Flow

### High-Level System Design
The ShellX environment decouples input collection, string parsing, routing (dispatching), and command execution into isolated modular steps.

```mermaid
graph TD
    A[User Input via stdin] --> B[Shell Loop: shell.c]
    B --> C[Zero-Allocation Tokenizer: parser.c]
    C --> D[Command Dispatcher: dispatcher.c]
    D -->|Internal Commands| E[Builtin Handlers: builtin.c]
    D -->|External Commands & Process Mode| F[Process Engine: Fork + Exec]
    D -->|External Commands & Thread Mode| G[Thread Engine: Pthread + System]
    F -->|Spawn Child Process| H[./commands/binary]
    G -->|Create Thread & Invoke System| I[./commands/binary]
    E --> J[stdout / stderr]
    H --> J
    I --> J
```

### Process Execution Flow (Fork/Exec)
When a command is executed in standard mode, the dispatcher isolates it in a cloned parent environment.

```mermaid
sequenceDiagram
    participant Shell as Parent ShellX (main)
    participant Kernel as Operating System Kernel
    participant Child as Child Process
    participant Bin as Command Binary (e.g., ./commands/ls)

    Shell->>Kernel: fork() system call
    Kernel-->>Shell: Returns Child PID (>0)
    Kernel-->>Child: Clones process; Returns 0
    Note over Shell: Parent waits via wait(NULL)
    Note over Child: Path: "./commands/ls"
    Child->>Kernel: execl(path, argv[0], ...)
    Kernel->>Bin: Overwrites address space & runs
    Bin->>Kernel: exit(status)
    Kernel-->>Shell: Child terminates, returns control
```

### Thread Execution Flow (&t Mode)
If a command is suffixed with `&t`, the shell intercepts the command, mutates the token array, and launches a concurrent thread.

```mermaid
sequenceDiagram
    participant Shell as Main Thread (shell.c)
    participant Thread as Worker Thread (thread_function)
    participant Sys as system() execution shell
    participant Bin as Command Binary

    Shell->>Shell: Identify "&t" suffix and remove it
    Shell->>Shell: Format full command line string
    Shell->>Thread: pthread_create(&thread_id, NULL, thread_function, arg)
    Shell->>Shell: pthread_join(thread_id) (blocks main thread)
    Note over Thread: Execute thread_function()
    Thread->>Sys: system("./commands/command [args]")
    Sys->>Bin: Executed under standard shell process
    Bin-->>Sys: Returns status
    Sys-->>Thread: system() completes
    Thread-->>Shell: Thread exits; pthread_join releases
```

### Request Lifecycle
The life of a user command through the ShellX system:

```mermaid
stateDiagram-v2
    [*] --> Prompt : Display shellx>
    Prompt --> Reading : Wait for stdin
    Reading --> Tokenizing : getline() returns string
    Tokenizing --> Dispatching : tokenize() returns array of char*
    
    state Dispatching {
        [*] --> SuffixCheck
        SuffixCheck --> ThreadFlagOn : Ends with "&t" (removes suffix)
        SuffixCheck --> ProcessFlagOn : Standard command
        
        ThreadFlagOn --> BuiltinCheck
        ProcessFlagOn --> BuiltinCheck
        
        BuiltinCheck --> ExecuteBuiltin : Match (cd, pwd, echo, clear)
        BuiltinCheck --> FindExternal : Mismatch
        
        FindExternal --> CommandNotFound : File not executable
        FindExternal --> ExecuteExternal : File executable
    }

    ExecuteBuiltin --> [*]
    CommandNotFound --> Prompt : Print command not found to stderr
    
    state ExecuteExternal {
        [*] --> ExecutionMode
        ExecutionMode --> ThreadFork : Thread mode active
        ExecutionMode --> ProcessFork : Process mode active
        
        ThreadFork --> PthreadCreate : pthread_create()
        PthreadCreate --> SystemCall : system(formatted_cmd)
        SystemCall --> PthreadJoin : wait for thread termination
        
        ProcessFork --> ForkCall : fork()
        ForkCall --> ChildExec : in Child (execl)
        ForkCall --> ParentWait : in Parent (wait)
    }
    
    PthreadJoin --> [*]
    ParentWait --> [*]
```

---

## Folder Structure

```
shellx/
├── commands/             # Source code and binaries for external commands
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
├── README.md             # Project documentation (this file)
└── t1.txt                # Root-level validation text file
```

---

## Technology Stack

- **Core Logic Language**: C (C99 standard, conforming to POSIX.1-2001 and POSIX.1-2008 standards).
- **Concurrency & Multithreading**: POSIX Threads Library (`libpthread`).
- **Build System**: GNU Make.
- **Compiler**: GCC / Clang with flags `-Wall -Wextra -Wpedantic -g -pthread`.
- **System Call Interface**: POSIX standard API (`unistd.h`, `sys/types.h`, `sys/wait.h`, `sys/stat.h`, `dirent.h`).

---

## Local Development & Build Instructions

### Prerequisites
Ensure your development machine has a standard C compiler (`gcc` or `clang`) and `make` installed.

### Compilation
Compile the shell executable and all custom external command binaries with a single command:
```bash
make
```
This performs the following actions:
1. Compiles the modular objects (`builtin.o`, `dispatcher.o`, `parser.o`, `shell.o`, `thread.o`, `main.o`) in `src/`.
2. Links the objects into the main shell binary: `./shellx`.
3. Compiles each custom external command inside `commands/` into a standalone executable (e.g., `./commands/ls`, `./commands/cat`).

### Executing the Shell
Run the compiled shell:
```bash
./shellx
```

### Cleaning Up
Remove all compiled object files, the main binary, and command executables:
```bash
make clean
```

---

## API & Function Overview

The internal architecture uses modular headers to structure components:

### 1. Shell Loop ([shell.h](file:///Users/legend27648/agy_project/shellx/include/shell.h) / [shell.c](file:///Users/legend27648/agy_project/shellx/src/shell.c))
- **`void start_shell(void)`**
  Main loop of the shell. Spits out `shellx> `, polls user commands using `getline`, executes the tokenizer, matches the `exit` command, and routes inputs to `dispatch_command`.

### 2. Tokenizer ([parser.h](file:///Users/legend27648/agy_project/shellx/include/parser.h) / [parser.c](file:///Users/legend27648/agy_project/shellx/src/parser.c))
- **`char **tokenize(char *line)`**
  Splits a raw input string into token arrays using reentrant `strtok_r`. Terminates the list with a `NULL` pointer. Max tokens is bounded at 64.
- **`void free_tokens(char **tokens)`**
  Deallocates the pointer array list.

### 3. Command Dispatcher ([dispatcher.h](file:///Users/legend27648/agy_project/shellx/include/dispatcher.h) / [dispatcher.c](file:///Users/legend27648/agy_project/shellx/src/dispatcher.c))
- **`int is_external_command(char *command)`**
  Validates if a command matches an executable file inside the `./commands/` folder using `access(path, X_OK)`.
- **`void dispatch_command(int argc, char **tokens)`**
  Validates inputs, detects the thread-execution suffix (`&t`), evaluates internal vs. external routing, and spawns the appropriate context (process or thread).

### 4. Thread Runner ([thread.h](file:///Users/legend27648/agy_project/shellx/include/thread.h) / [thread.c](file:///Users/legend27648/agy_project/shellx/src/thread.c))
- **`void *thread_function(void *arg)`**
  Runner function passed to `pthread_create`. Invokes `system()` with the formatted command-line string.
- **`void run_in_thread(char *full_command)`**
  Orchestrates thread initialization and blocks execution using `pthread_join` until the worker thread exits.

### 5. Builtins ([builtin.h](file:///Users/legend27648/agy_project/shellx/include/builtin.h) / [builtin.c](file:///Users/legend27648/agy_project/shellx/src/builtin.c))
- **`void builtin_pwd(int argc, char *argv[])`**
  Fetches the current working directory path via `getcwd` and prints to standard output.
- **`void builtin_echo(int argc, char *argv[])`**
  Prints the arguments array separated by spaces.
- **`int builtin_cd(int argc, char *argv[])`**
  Modifies the process's working directory via `chdir`.
- **`void builtin_clear(void)`**
  Clears the terminal workspace.

---

## Supported Commands & Flags

### Built-in Commands
*   `cd` - Change process working directory.
*   `pwd` - Print absolute path of current working directory.
*   `echo` - Print arguments to standard output.
*   `clear` - Clear the terminal screen.
*   `exit` - Terminate the shell.

### Custom External Commands (Located in `./commands/`)
*   `ls`: Lists directory contents.
    *   `-a`: Include hidden files (starting with `.`).
    *   `-l`: Display file types (`DIR` / `FILE`).
*   `cat`: Concatenates files and prints on standard output.
    *   `-n`: Number all output lines.
    *   `-E`: Display `$` at the end of each line.
*   `date`: Print the system date and time.
    *   `-u`: Print UTC time.
    *   `-y`: Print only the current year.
*   `mkdir`: Make directories.
    *   `-v`: Verbose mode (prints confirmation message).
    *   `-m`: Set secure permissions (defaults to `0700` with this flag).
*   `rm`: Remove files or directories.
    *   `-i`: Interactive mode (prompts for `y/n` before removal).
    *   `-v`: Verbose mode (explains what was removed).

---

## Security Model & Corner Case Defense

### Process Isolation & Sandbox Boundaries
The shell enforces a sandboxed environment for external commands. It does not execute commands from the system's global `PATH` environment variable. Instead, it restricts execution to binary files inside the `./commands/` directory. This design keeps shell execution isolated from the host machine's system utilities.

### Defensive Design Safeguards
ShellX implements defensive code patterns to handle common shell exploitation vectors:

| Vulnerability / Edge Case | Defensive Countermeasure | Impact |
| :--- | :--- | :--- |
| **Empty Input / Whitespace** | The parser returns `NULL` and the command loop skips execution. | Prevents null pointer crashes and useless fork cycles. |
| **Null Pointer Execution** | The dispatcher performs check validations on the tokens list before command execution. | Avoids segmentation faults from empty command lines. |
| **Excessive Arguments** | Normal command dispatching is strictly capped at `argc <= 3` (command name + 2 arguments). | Prevents buffer overflows and blocks malicious argument injection. |
| **Nonexistent / Non-executable Utilities** | Commands are verified via `access(path, X_OK)` before calling `fork`. | Avoids spawning zombie processes when executing invalid commands. |
| **Input Buffer Overrun** | Utilizes dynamic allocations via `getline()` to automatically resize user input buffers. | Prevents stack smashing and buffer overruns during long input entry. |
| **Uncontrolled Buffer Writing** | Uses `snprintf` instead of `sprintf` to format all command execution paths. | Safeguards paths against string formatting exploits. |

---

## Performance Optimizations

### 1. In-Place Zero-Allocation Tokenization
Rather than allocating new string space for every token parsed, `tokenize()` modifies the input string buffer directly. `strtok_r` replaces spaces, tabs, and newline delimiters with null terminators (`\0`). The token array stores pointers directly to positions in the input buffer, minimizing memory allocations.

### 2. Stream Buffer Flushing
Because stdout is buffered by default, printing the command prompt could cause delays in terminal output. ShellX resolves this by calling `fflush(stdout)` immediately after displaying the prompt. This forces the OS to flush stdout buffers, keeping the prompt display synchronized with stdin input.

---

## Product Showcase

This section details how ShellX operates, highlighting key user interaction states.

### Interactive Collage Recommendation
For a visual overview of ShellX, lay out terminal screenshots in a grid:
```
┌───────────────────────────────────────┬───────────────────────────────────────┐
│        [1] Shell Initialization       │         [2] Builtin Executions        │
│    (gcc Makefile compilation and      │   (cd to a folder, check with pwd,    │
│     start-up prompt display screen)   │    and output args using echo)        │
├───────────────────────────────────────┼───────────────────────────────────────┤
│        [3] External Commands          │         [4] Thread Mode (&t)          │
│    (Executing sandboxed ls, cat,      │    (Invoking ls&t and rm&t to check   │
│     mkdir, and rm utilities)          │     the POSIX thread launch path)     │
└───────────────────────────────────────┴───────────────────────────────────────┘
```

### Detailed Showcase Screen Captures

#### 1. Shell Compilation & Prompt Startup
- **Purpose**: Displays build execution and initial shell state.
- **Visual Elements**: Compilation warnings checked via `-Wall`, compilation of source files and custom commands, and launch displaying the `shellx> ` prompt.
- **Suggested Filename**: `screenshot_compile_and_startup.png`

#### 2. Internal Command Handling (pwd, cd, echo)
- **Purpose**: Demonstrates built-in argument validation.
- **Visual Elements**:
  - `cd` with no arguments prints `cd: missing operand`.
  - `cd` with too many arguments prints `cd: too many arguments`.
  - `pwd` prints the absolute path of the directory.
  - `echo Hello World` prints `Hello World`.
- **Suggested Filename**: `screenshot_internal_commands.png`

#### 3. Standard Process Mode Execution (ls, cat, mkdir)
- **Purpose**: Shows the `fork()` -> `execl()` process flow.
- **Visual Elements**:
  - `mkdir test_dir` creates a new directory.
  - `ls` lists files, showing `test_dir`.
  - `cat commands/file.txt` outputs contents of file.txt.
- **Suggested Filename**: `screenshot_process_execution.png`

#### 4. Thread-Based Command Execution Mode (&t Suffix)
- **Purpose**: Illustrates thread-based concurrent task execution.
- **Visual Elements**: Command `ls&t` lists current files; command `rm&t t1.txt` deletes a file. The shell intercepts `&t`, truncates tokens, creates a thread, and uses `system()` to run the command.
- **Suggested Filename**: `screenshot_thread_execution.png`

#### 5. Graceful Degradation & Error States
- **Purpose**: Shows how the shell handles invalid inputs.
- **Visual Elements**: Entering a nonexistent command prints `shellx: command not found: <cmd>`, and executing a command with more than two arguments prints `Too many arguments (max 2 supported)`.
- **Suggested Filename**: `screenshot_error_handling.png`

#### 6. Shell Exit and Universe Destruction
- **Purpose**: Shows shell termination.
- **Visual Elements**: Running the `exit` command prints `Universe Destroyed :)` and exits back to the parent host shell.
- **Suggested Filename**: `screenshot_exit_sequence.png`

---

## Engineering Journey

### Project Inception & Abstraction Research
The development of ShellX began on June 22, 2026. The primary goal was to explore the core abstractions of operating systems—processes, threads, and memory spaces—from first principles. 

Rather than jumping directly into coding, the development process began by researching Unix system calls via system manuals (`man fork`, `man exec`, `man waitpid`, `man pthread_create`). Stands-alone test cases were written to verify system call behaviors under different conditions.

```mermaid
gantt
    title ShellX Development Timeline
    dateFormat  YYYY-MM-DD
    section Phase 1: Research
    man pages & stand-alone test beds  :active, 2026-06-22, 1d
    section Phase 2: Core Shell
    Input parser & pwd built-in        :2026-06-22, 1d
    cd, echo, & fork process control   :2026-06-22, 1d
    Custom external utilities (ls,cat) :2026-06-22, 1d
    section Phase 3: Concurrency
    Thread experiments (PID vs TID)    :2026-06-30, 1d
    Pthread &t mode integration        :2026-06-30, 1d
    section Phase 4: Final Audits
    Memory leak checks & docs audit    :2026-06-30, 1d
```

### The Virtual Memory Experiment
To investigate how processes isolate memory, we created `experiments/fork_02.c`. We defined an integer `x = 10`, printed its virtual address, called `fork()`, and then modified `x` in both parent and child processes.

```
[Before fork] x = 10, Address = 0x7ffeef3ab4bc
[Child Process] Modifying x to 100...
[Child Process] x = 100, Address = 0x7ffeef3ab4bc
[Parent Process] Modifying x to 200...
[Parent Process] x = 200, Address = 0x7ffeef3ab4bc
```

This experiment demonstrated that while both parent and child processes reported the same virtual address (`0x7ffeef3ab4bc`), their physical addresses were mapped differently. Modifying the variable in one process did not affect the other, illustrating virtual memory page isolation and copy-on-write page tables.

### Understanding Thread vs. Process Execution
Next, we investigated thread execution using `experiments/thread_02.c` and `experiments/thread_03.c`. By creating a child thread and printing details in both contexts, we observed:

```
[Main Thread]  PID: 45212, Thread ID: 140735732104192
[Child Thread] PID: 45212, Thread ID: 123145328453632
```

Unlike processes, threads share the same PID but have different thread IDs. Further, modifying a global variable `x` inside a thread instantly changed the value observed by the main thread. This highlighted the main trade-off in concurrency: processes isolate memory for safety, while threads share memory, which improves speed but requires synchronization.

---

## Development Timeline

### Day 1 — June 22, 2026: Core Architecture & Process Control

#### 12:37 PM — Project Initialization (`fde9219`)
- **Decision**: Initialized Git repository, established directory layout (`src/`, `include/`, `commands/`, `experiments/`), and created initial project rules.
- **Why**: Structured directory layout from the start to separate header files, sources, external commands, and research experiments.
- **Trade-offs**: Spent more initial time organizing the directory structure rather than writing code, but this prevented header inclusion errors later.
- **Impact**: Clean structure allowed concurrent work on parsing and command dispatch.

#### 01:01 PM — Documenting Theoretical Base (`2d6783a`)
- **Decision**: Created documentation markdown files in `docs/` and `notes/`.
- **Why**: Solidified understanding of POSIX standard interfaces before starting implementation.
- **Impact**: Kept code changes aligned with standard POSIX requirements.

#### 02:58 PM — Process Creation Research (`6e7f7b0`)
- **Decision**: Wrote `fork_01.c` and `fork_02.c` experiments.
- **Why**: Proved copy-on-write memory mechanics and verified child/parent return codes.
- **Lessons**: Verified that virtual address layouts are cloned, but physical frames decouple after modification.

#### 05:29 PM — The Prompt & PWD implementation (`3094ae1`)
- **Decision**: Implemented `start_shell` main loop, `tokenize()` via `strtok_r`, and the `pwd` built-in command.
- **Why**: Used `strtok_r` instead of standard `strtok` to ensure parsing is thread-safe and reentrant, supporting the upcoming thread-based execution mode.
- **Impact**: Built-in commands run instantly inside the shell process without process creation overhead.

#### 07:50 PM — Builtins Expansion & Forking Dispatcher (`855a562`)
- **Decision**: Added `cd` and `echo` builtins, and implemented process creation logic using `fork()` in `src/dispatcher.c`.
- **Why**: Decoupled command validation from execution, allowing the shell to fail early before calling `fork`.
- **Impact**: Successfully executed external system binaries using path lookups.

#### 08:04 PM — Custom External Utilities (`8b3366e`)
- **Decision**: Wrote external command implementations in C: `ls.c` (directory stream readdir), `cat.c` (chunked read/write I/O), `mkdir.c` (dir creation permissions), `rm.c` (inode unlink), and `date.c` (time structures).
- **Why**: Built custom binaries instead of invoking host system binaries to ensure execution was sandboxed within the `./commands/` folder.
- **Trade-offs**: Built basic utilities that only handle main arguments (e.g., exactly 1 file parameter for `cat` and `rm`), rather than implementing full GNU options.

---

### Day 2 — June 30, 2026: Concurrency, Synchronization & Polishing

#### 01:48 PM — Concurrency Verification & Threading Logic (`f9484fe`)
- **Decision**: Wrote thread sandbox tests (`thread_01.c`, `thread_02.c`, `thread_03.c`) and implemented thread dispatcher logic in `src/thread.c`.
- **Why**: Verified PID and global variable sharing across threads.
- **Impact**: Integrated thread creation using POSIX threads.

#### 02:00 PM — Suffix Interception & Polishing (`66e90bc`)
- **Decision**: Implemented `&t` suffix parsing. The dispatcher mutates the command token array in-place, removing `&t` and calling the thread runner. Also added the `clear` builtin command.
- **Why**: Handled suffix truncation safely to avoid incorrect argument checks inside the external binaries.
- **Impact**: Seamless execution of thread-based commands (e.g., `ls&t`).

#### 02:04 PM — Binary Cleanup (`b5e25a8`)
- **Decision**: Removed generated testing binaries from git tracking and updated `.gitignore` rules.
- **Why**: Kept the repository clean and repository size minimal.

---

## Testing Strategy

### 1. Verification of System Call Usage
We verified shell system calls by monitoring process creation:
- **`fork()`**: Parent logs check that return value matches the child's PID, while the child verifies its return value is `0`.
- **`execl()`**: Verified that control is replaced upon successful call, and errors are handled with `perror()` if the path is invalid.
- **`wait()`**: Verified that the parent shell blocks execution until the child exits, preventing zombie processes.

### 2. Verification of POSIX Threads & system()
We verified thread-based execution by monitoring thread behavior:
- **`pthread_create()`**: Verified that worker threads run concurrent tasks.
- **`system()`**: Verified that executing commands inside threads works correctly.
- **`pthread_join()`**: Verified that the main thread waits for the worker thread to exit, preventing resource leaks.

### 3. Verification of Core Edge Cases

The codebase has been verified against the following edge cases:

| Action | Target Command | Input Payload | Expected Output | Status |
| :--- | :--- | :--- | :--- | :--- |
| **cd Null Check** | `cd` | `cd` | `cd: missing operand` | PASSED |
| **cd Argument Overrun** | `cd` | `cd dir1 dir2` | `cd: too many arguments` | PASSED |
| **Invalid Option Parsing** | `any external` | `date -x` | `date: invalid option '-x'` | PASSED |
| **cat Missing Operand** | `cat` | `cat` | `cat: missing filename` | PASSED |
| **cat Nonexistent File** | `cat` | `cat missing.txt` | `cat: cannot open file: No such file or directory` | PASSED |
| **rm Missing Operand** | `rm` | `rm` | `rm: missing operand` | PASSED |
| **rm Directory Protection** | `rm` | `rm test_dir` | `rm: cannot remove: Operation not permitted` | PASSED |
| **mkdir Missing Operand** | `mkdir` | `mkdir` | `mkdir: missing operand` | PASSED |
| **mkdir Collision Avoidance** | `mkdir` | `mkdir existing_dir` | `mkdir: cannot create directory: File exists` | PASSED |
| **Argument Bound Check** | `any external` | `ls arg1 arg2 arg3` | `Too many arguments (max 2 supported)` | PASSED |
| **Command Found Validation** | `invalid cmd` | `fake_cmd` | `shellx: command not found: fake_cmd` | PASSED |

---

## Contributing & Code Style

### Code Formatting
ShellX follows strict POSIX and standard C code style guidelines:
- Indentations use 4 spaces.
- Every function must document parameters and return codes.
- Local variables must be defined at the beginning of blocks (conforming to early C standards).
- System call returns must be checked for error codes (e.g., checking for `-1` or `NULL`).

### Development Pipeline
Before submitting a pull request, verify that:
1. The code compiles without warnings: `make clean && make`.
2. All test cases in the verification table pass.
3. Memory allocations are checked and freed.

---

## Support & Maintainers

- **Hariom Kumar Bharti** — Computer Science Sophomore, IIIT-Delhi.
  - GitHub: [@L9G9N0](https://github.com/L9G9N0)
  - Contact: [hackerdc8287@gmail.com](mailto:hackerdc8287@gmail.com)

---

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.