# ShellX

A modular, POSIX-compliant UNIX/Linux shell environment demonstrating process architecture, low-level system call dispatch, thread-based concurrency, and virtual memory isolation.

---

## 1. Project Overview & Scope

### 1.1 Problem Statement
Modern operating systems isolate application processes from underlying kernel activities through multiple layers of language runtimes and high-level wrappers. This abstraction obscures fundamental operating systems principles, such as process instantiation, execution space mapping, signal propagation, thread scheduling, and virtual address space layout control.

### 1.2 Purpose of ShellX
ShellX is a low-level systems programming implementation designed to expose these core systems concepts. Built in C99, the shell provides two distinct execution engines for running user commands:
1. **Process-Based Execution**: Standard commands spawn independent child processes using the classic `fork()`, `execl()`, and `wait()` synchronization system calls.
2. **Thread-Based Execution**: Commands suffixed with `&t` execute within a lightweight, concurrent thread context utilizing `pthread_create()`, `pthread_join()`, and standard command execution wrappers.

To ensure complete environmental control, the shell executes custom external commands compiled as independent C programs rather than invoking global system utilities.

---

## 2. Repository & Directory Structure

The repository is organized modularly to decouple the core shell components from test bed experiments and external utilities.

```
shellx/
├── src/                  # Core ShellX implementation source files
│   ├── main.c            # Program entrypoint (sets up unbuffered I/O and triggers loop)
│   ├── shell.c           # Main interactive prompt loop (handles prompt rendering and I/O)
│   ├── parser.c          # Tokenizer module (performs zero-allocation in-place string parsing)
│   ├── dispatcher.c      # Command router (verifies commands and selects process/thread paths)
│   ├── builtin.c         # Internal commands implementations (cd, pwd, echo, clear)
│   └── thread.c          # Thread management layer (handles POSIX thread initialization)
├── include/              # Modular interface declarations (header files)
│   ├── shell.h           # Prototypes for the interactive shell loop
│   ├── parser.h          # Prototypes for string parsing and memory cleanup
│   ├── dispatcher.h      # Prototypes for path checks and command dispatching
│   ├── builtin.h         # Prototypes for internal built-in commands
│   └── thread.h          # Prototypes for POSIX thread execution functions
├── commands/             # Standalone C source files and compiled binaries for external tools
│   ├── ls.c              # Custom list directory utility
│   ├── cat.c             # Custom concatenate and stream files utility
│   ├── date.c            # Custom time and date formatting utility
│   ├── mkdir.c           # Custom directory creation utility
│   └── rm.c              # Custom file unlinking utility
├── experiments/          # Concept validation experiments for virtual memory and execution
│   ├── fork_01.c         # Spawns a process and logs PID/PPID structures
│   ├── fork_02.c         # Verifies virtual memory address mapping and Copy-on-Write behavior
│   ├── thread_01.c       # Verifies basic POSIX thread initialization
│   ├── thread_02.c       # Validates PID sharing and TID divergence across threads
│   └── thread_03.c       # Demonstrates global variables modification in a shared memory context
├── docs/                 # System architecture and design documentation
│   ├── design.md         # Flowchart of the main loop logic
│   └── bugs.md           # Maintenance logs for tracking and fixing edge cases
├── notes/                # Technical operating systems reference notes
│   ├── linux.md          # Fundamentals of UNIX architectures
│   ├── process.md        # Study of process control block states
│   └── system_calls.md   # Reference manual for POSIX calls
├── research/             # Development reference materials
│   ├── daily_log.md      # Development diary
│   ├── questions.md      # Edge case investigations
│   └── references.md     # Citations from standard manual pages
├── Makefile              # Automation script for building the shell and external utilities
├── .gitignore            # Exclusions for object files and compiled binaries
└── t1.txt                # Root-level file used for read/write verification
```

---

## 3. Engineering Journey: First Principles Systems Programming

### 3.1 First Principles Learning Philosophy
The development of ShellX was driven by a first-principles approach to systems programming. Rather than treating POSIX APIs as black boxes or copying boilerplate code, every system interface was systematically analyzed and verified before integration.

The development lifecycle for every system call followed a strict process:
1. **Manual Investigation**: Reading the POSIX programmer's manuals (`man 2` and `man 3`) to understand the exact function signature, required header files, parameters, return codes, and possible error constants (`errno`).
2. **Sandbox Prototyping**: Writing isolated programs in the `experiments/` directory to observe real operating system behavior.
3. **Behavioral Verification**: Testing edge cases, failure states, and resource constraints inside the sandbox.
4. **Integration**: Incorporating the verified logic into the modular architecture of ShellX.

```
+--------------------+      +--------------------+      +--------------------+
|  Read POSIX Manual | ---> | Write Sandbox Test | ---> | Verify OS Behavior |
|  (man page check)  |      |   (experiments/)   |      |  (resource limits) |
+--------------------+      +--------------------+      +--------------------+
                                                                   |
                                                                   v
+--------------------+      +--------------------+      +--------------------+
| Commit to Git &    | <--- | Modular Integration| <--- | Fix Memory Leaks & |
| Verify Test Matrix |      |  (src/ & include/) |      | Compiler Warnings  |
+--------------------+      +--------------------+      +--------------------+
```

### 3.2 Process Abstraction & Space Isolation
Understanding how Unix forks and executes commands was the first major engineering challenge.
*   **The Process Concept**: A process is a running instance of a program, represented in the kernel by a Process Control Block (PCB) containing an isolated virtual memory space (text, data, heap, stack), a file descriptor table, and execution credentials.
*   **The fork() Mechanism**: When `fork()` is called, the kernel duplicates the calling process. Instead of copying all physical memory frames, the kernel uses Copy-on-Write (COW), copying only the page tables. The child process receives its own virtual space, but shares the same physical memory frames as the parent until a modification occurs.
*   **The exec() Transition**: To execute a command, the child process calls `execl()`. This system call replaces the virtual memory space of the child process with a new program image (e.g. `./commands/ls`).
*   **Synchronous Execution via wait()**: If the parent process did not call `wait()`, the child process would become a zombie upon exiting because its entry in the kernel's process table remains until the parent reads its exit status. Calling `wait()` blocks the parent shell, prevents zombie accumulation, and serializes console input and output.

### 3.3 Thread Concurrency & Shared Address Spaces
To implement thread-based execution (triggered by the `&t` suffix), we researched POSIX threads (`libpthread`).
*   **Threads vs. Processes**: Unlike processes, which are isolated, threads share the same virtual address space, file descriptors, and global variables.
*   **Threading Implementation**: In thread mode, ShellX calls `pthread_create()` to spawn a worker thread that runs `thread_function()`. Inside this thread, the command is executed using `system()`.
*   **Thread Synchronization**: The main thread calls `pthread_join()`, blocking until the worker thread exits. This prevents resource leaks and synchronizes command output with the shell prompt.

### 3.4 Software Architecture Evolution
ShellX evolved from a monolithic single-file prototype into a clean, modular architecture:
*   **Module Separation**: The command-line reader, string tokenizer, command dispatcher, built-in commands, and thread executor were separated into distinct files under `src/` and `include/`.
*   **Parser & Dispatcher Separation**: Decoupling the tokenizer (`parser.c`) from the routing layer (`dispatcher.c`) ensured that input validation occurred before any processes or threads were spawned.
*   **Warning and Memory Leak Audits**: All modules were compiled with strict compiler flags (`-Wall -Wextra`) to eliminate warnings. Memory checks using Valgrind ensured that all heap allocations (such as `getline` buffers and token lists) were properly freed.
*   **Incremental Git Workflow**: Features were implemented incrementally. The process model was completed and stabilized before introducing the thread execution model.

---

## 4. Systems Validation Experiments

The tests in the `experiments/` directory verify key operating system behaviors regarding process separation, virtual memory mapping, and thread resource sharing.

### 4.1 Experiment 1: Process Spawning & PID Verification (`experiments/fork_01.c`)
*   **Objective**: Verify the return values of `fork()` and process hierarchy relationships.
*   **Expected Behavior**: `fork()` returns `0` inside the child process, and returns the child's PID inside the parent process. The parent's PID (`getpid()`) should match the child's parent PID (`getppid()`).
*   **Observed Behavior**:
    ```
    Hello Universe ! My PID before calling fork is 48210
    parent process
    Hello Universe ! My PID calling fork is 48210
    Hello Universe! I am the PPID 48201
    Hello Universe! I am the return value 48211
    child process
    Hello Universe ! My PID calling fork is 48211
    Hello Universe! I am the PPID 48210
    Hello Universe! I am the return value 0
    ```
*   **Lessons Learned**: The OS scheduler runs the parent and child processes concurrently. The return value of `fork()` is the only way for the code to determine whether it is executing in the parent or child context.

### 4.2 Experiment 2: Virtual Memory & Copy-on-Write (`experiments/fork_02.c`)
*   **Objective**: Prove that processes have isolated virtual address spaces despite printing identical pointer addresses.
*   **Expected Behavior**: An integer `x` declared before `fork()` will have the same virtual address in both the parent and child processes. However, modifying `x` in the child process should not modify `x` in the parent.
*   **Observed Behavior**:
    ```
    Address of main = 0x100000d60
    Hello Universe ! My PID before calling fork is 48290
    Hello Universe! I am the x 10
    Hello Universe! I am the x memory address 0x7ffeef3ab4bc
    child process
    Address of main = 0x100000d60
    Hello Universe ! My PID after calling fork is 48291
    Hello Universe! I am the x 100
    Hello Universe! I am the x memory address 0x7ffeef3ab4bc
    parent process
    Address of main = 0x100000d60
    Hello Universe ! My PID after calling fork is 48290
    Hello Universe! I am the x 200
    Hello Universe! I am the x memory address 0x7ffeef3ab4bc
    ```
*   **Lessons Learned**: Modern operating systems isolate process virtual memory. Although the virtual address (`0x7ffeef3ab4bc`) is identical in both processes, the memory management unit (MMU) maps them to different physical frames. The physical frame is duplicated only when a write operation occurs (Copy-on-Write).

### 4.3 Experiment 3: Thread Creation & Process Identifiers (`experiments/thread_02.c`)
*   **Objective**: Verify that threads share the same process space (PID) but have unique Thread IDs (TIDs).
*   **Expected Behavior**: The main thread and the child thread should report the same PID, but different TIDs.
*   **Observed Behavior**:
    ```
    --- Thread Concept Proof ---
    [Main Thread]  PID: 48312
    [Main Thread]  Thread ID: 140735732104192

    Creating child thread...

    [Child Thread] PID: 48312
    [Child Thread] Thread ID: 123145328453632

    Experiment Complete.
    ```
*   **Lessons Learned**: Threads are execution contexts within the same process. They share all process resources, including file descriptors, signals, and virtual address layouts.

### 4.4 Experiment 4: Shared Memory Variable Modification (`experiments/thread_03.c`)
*   **Objective**: Verify that threads share memory by modifying a global variable inside a worker thread.
*   **Expected Behavior**: Modifying a global variable `x` inside the child thread will immediately update the value of `x` for the main thread.
*   **Observed Behavior**:
    ```
    --- Shared Memory Concept Proof ---
    [Main Thread]  Before thread creation, x = 10
    [Child Thread] Modifying x...
    [Child Thread] x = 100
    [Main Thread]  After thread join, x = 100

    Experiment Complete.
    ```
*   **Lessons Learned**: Threads share the data and heap segments of virtual memory. This allows fast communication between threads but introduces race conditions, requiring synchronization mechanisms (like mutexes) in multi-threaded systems.

---

## 5. Architectural Design & Concurrency Model

### 5.1 Main Architecture Design
The high-level structure of ShellX consists of the following components:

```mermaid
graph TD
    A[User Input via stdin] --> B[Shell Loop: src/shell.c]
    B --> C[Tokenizer: src/parser.c]
    C --> D[Dispatcher: src/dispatcher.c]
    D -->|Built-in Command| E[Built-in Handlers: src/builtin.c]
    D -->|External Command| F{Execution Mode}
    F -->|Process Mode| G[Process Spawner: fork + execl]
    F -->|Thread Mode &t Suffix| H[Thread Spawner: pthread + system]
    G -->|Child Process| I[./commands/binary]
    H -->|Worker Thread| J[./commands/binary]
    E --> K[stdout / stderr]
    I --> K
    J --> K
```

### 5.2 Command Execution Lifecycle
The following sequence diagram outlines the process of executing a command in ShellX:

```mermaid
sequenceDiagram
    participant Terminal as User / stdin
    participant Shell as start_shell() (shell.c)
    participant Parser as tokenize() (parser.c)
    participant Dispatcher as dispatch_command() (dispatcher.c)
    participant ChildProc as Child Process (fork/execl)
    participant ThreadWorker as Worker Thread (pthread/system)

    Terminal->>Shell: Input string (e.g. ls -l)
    Shell->>Shell: Render prompt shellx>
    Shell->>Parser: Raw line pointer
    Parser-->>Shell: Tokenized array (char**)
    Shell->>Dispatcher: tokens, argc
    
    alt is cd / pwd / echo / clear
        Dispatcher->>Dispatcher: Run built-in function
    else is External (Process Mode)
        Dispatcher->>ChildProc: fork() child process
        activate ChildProc
        ChildProc->>ChildProc: execl("./commands/cmd", ...)
        Note over ChildProc: Replaces address space
        ChildProc-->>Dispatcher: Child exits
        deactivate ChildProc
    else is External (Thread Mode &t)
        Dispatcher->>ThreadWorker: pthread_create(thread_function)
        activate ThreadWorker
        ThreadWorker->>ThreadWorker: system("./commands/cmd")
        ThreadWorker-->>Dispatcher: Thread joined via pthread_join()
        deactivate ThreadWorker
    end

    Dispatcher-->>Shell: Execution finished
    Shell->>Parser: free_tokens(tokens)
    Shell->>Terminal: Re-render prompt
```

---

## 6. POSIX API Reference Documentation

Below is the list of POSIX and standard APIs utilized in the development of ShellX.

### 6.1 Input & String Parsing

#### `getline()`
*   **Purpose**: Read an entire line from a stream, allocating memory dynamically if needed.
*   **Header File**: `<stdio.h>`
*   **Signature**: `ssize_t getline(char **lineptr, size_t *n, FILE *stream);`
*   **Parameters**:
    *   `lineptr`: Pointer to the buffer containing the read text.
    *   `n`: Pointer to the size of the allocated buffer.
    *   `stream`: Input stream to read from (e.g., `stdin`).
*   **Return Value**: Number of characters read (including the newline character), or `-1` on failure or EOF.
*   **Why used in ShellX**: To read user inputs of arbitrary length safely without stack buffer overflows.
*   **Failure Conditions**: Returns `-1` if memory allocation fails or EOF is encountered.

#### `strtok_r()`
*   **Purpose**: Tokenize a string in a thread-safe and reentrant manner.
*   **Header File**: `<string.h>`
*   **Signature**: `char *strtok_r(char *str, const char *delim, char **saveptr);`
*   **Parameters**:
    *   `str`: String to tokenize (NULL on subsequent calls).
    *   `delim`: Delimiter characters (e.g., `" \t\n"`).
    *   `saveptr`: Pointer to a `char*` variable used internally to maintain context.
*   **Return Value**: Pointer to the next token, or `NULL` if no more tokens are found.
*   **Why used in ShellX**: To parse the command line into arguments safely without race conditions during thread execution.
*   **Failure Conditions**: Returns `NULL` if no tokens are found.

---

### 6.2 Process Management & Synchronization

#### `fork()`
*   **Purpose**: Create a new child process by duplicating the calling parent process.
*   **Header File**: `<unistd.h>`, `<sys/types.h>`
*   **Signature**: `pid_t fork(void);`
*   **Parameters**: None.
*   **Return Value**: Returns `0` to the child process, the child's PID to the parent process, or `-1` if the fork failed.
*   **Why used in ShellX**: To spawn isolated child processes to run external commands.
*   **Failure Conditions**: Returns `-1` if the process limit is reached (`EAGAIN`) or memory is exhausted (`ENOMEM`).

#### `execl()`
*   **Purpose**: Replace the current process image with a new program binary.
*   **Header File**: `<unistd.h>`
*   **Signature**: `int execl(const char *path, const char *arg0, ..., (char *)0);`
*   **Parameters**:
    *   `path`: Path to the executable binary.
    *   `arg0`: Command name (conventionally matches binary name).
    *   `...`: List of argument strings terminated by a `NULL` pointer.
*   **Return Value**: Only returns `-1` if the execution fails. Does not return on success.
*   **Why used in ShellX**: To run custom external binaries within the spawned child process.
*   **Failure Conditions**: Returns `-1` if the file is not found (`ENOENT`), permission is denied (`EACCES`), or arguments are too large (`E2BIG`).

#### `wait()` / `waitpid()`
*   **Purpose**: Block the calling process until a child process terminates.
*   **Header File**: `<sys/wait.h>`, `<sys/types.h>`
*   **Signature**: `pid_t wait(int *wstatus);` / `pid_t waitpid(pid_t pid, int *wstatus, int options);`
*   **Parameters**:
    *   `pid`: Target process ID to wait for (or `-1` for any child).
    *   `wstatus`: Pointer to an integer where the exit status of the child is stored.
    *   `options`: Execution flags (e.g. `0` for default blocking behavior).
*   **Return Value**: PID of the terminated child process, or `-1` on error.
*   **Why used in ShellX**: To synchronize the parent shell with the child process, preventing zombie processes.
*   **Failure Conditions**: Returns `-1` if there are no child processes to wait for (`ECHILD`).

---

### 6.3 Thread Management

#### `pthread_create()`
*   **Purpose**: Start a new concurrent thread in the calling process.
*   **Header File**: `<pthread.h>`
*   **Signature**: `int pthread_create(pthread_t *thread, const pthread_attr_t *attr, void *(*start_routine)(void *), void *arg);`
*   **Parameters**:
    *   `thread`: Pointer to a `pthread_t` structure that receives the thread ID.
    *   `attr`: Thread attributes (NULL for defaults).
    *   `start_routine`: Function pointer executed by the thread.
    *   `arg`: Argument passed to the thread start function.
*   **Return Value**: Returns `0` on success, or an error number on failure.
*   **Why used in ShellX**: To spawn a concurrent thread when running commands with the `&t` suffix.
*   **Failure Conditions**: Returns error codes if resources are exhausted (`EAGAIN`) or attributes are invalid (`EINVAL`).

#### `pthread_join()`
*   **Purpose**: Block until a specified thread terminates.
*   **Header File**: `<pthread.h>`
*   **Signature**: `int pthread_join(pthread_t thread, void **retval);`
*   **Parameters**:
    *   `thread`: Thread ID to wait for.
    *   `retval`: Pointer to a buffer where the thread's return value is stored.
*   **Return Value**: Returns `0` on success, or an error number on failure.
*   **Why used in ShellX**: To synchronize the main shell thread with the worker thread, freeing thread resources.
*   **Failure Conditions**: Returns error codes if a deadlock is detected (`EDEADLK`) or the thread is not joinable (`EINVAL`).

#### `system()`
*   **Purpose**: Execute a shell command string using the host system's command processor.
*   **Header File**: `<stdlib.h>`
*   **Signature**: `int system(const char *command);`
*   **Parameters**:
    *   `command`: Shell command string to execute.
*   **Return Value**: Termination status of the command.
*   **Why used in ShellX**: To execute command strings inside worker threads in thread mode.
*   **Failure Conditions**: Returns `-1` if process creation fails.

---

### 6.4 File System & Directory I/O

#### `getcwd()`
*   **Purpose**: Retrieve the absolute path of the current working directory.
*   **Header File**: `<unistd.h>`
*   **Signature**: `char *getcwd(char *buf, size_t size);`
*   **Parameters**:
    *   `buf`: Pointer to the character array where the path is copied.
    *   `size`: Size of the buffer.
*   **Return Value**: Pointer to the path string, or `NULL` on error.
*   **Why used in ShellX**: To implement the built-in `pwd` command.
*   **Failure Conditions**: Returns `NULL` if the buffer is too small (`ERANGE`) or permission is denied (`EACCES`).

#### `chdir()`
*   **Purpose**: Change the current working directory of the calling process.
*   **Header File**: `<unistd.h>`
*   **Signature**: `int chdir(const char *path);`
*   **Parameters**:
    *   `path`: Path to the target directory.
*   **Return Value**: Returns `0` on success, or `-1` on error.
*   **Why used in ShellX**: To implement the built-in `cd` command.
*   **Failure Conditions**: Returns `-1` if the path does not exist (`ENOENT`) or is not a directory (`ENOTDIR`).

#### `open()`
*   **Purpose**: Open a file descriptor for a file.
*   **Header File**: `<fcntl.h>`, `<sys/stat.h>`, `<sys/types.h>`
*   **Signature**: `int open(const char *pathname, int flags, mode_t mode);`
*   **Parameters**:
    *   `pathname`: Path to the target file.
    *   `flags`: File status flags (e.g. `O_RDONLY`).
    *   `mode`: Permissions used if creating the file.
*   **Return Value**: File descriptor integer, or `-1` on error.
*   **Why used in ShellX**: Used in the custom `cat` utility to open files for reading.
*   **Failure Conditions**: Returns `-1` if the file does not exist (`ENOENT`) or permissions prevent access (`EACCES`).

#### `read()`
*   **Purpose**: Read bytes from a file descriptor into a buffer.
*   **Header File**: `<unistd.h>`
*   **Signature**: `ssize_t read(int fd, void *buf, size_t count);`
*   **Parameters**:
    *   `fd`: File descriptor to read from.
    *   `buf`: Buffer where the read data is stored.
    *   `count`: Number of bytes to read.
*   **Return Value**: Number of bytes read, `0` at EOF, or `-1` on error.
*   **Why used in ShellX**: Used in the custom `cat` utility to read file data.
*   **Failure Conditions**: Returns `-1` if the descriptor is invalid (`EBADF`) or a hardware/network error occurs (`EIO`).

#### `write()`
*   **Purpose**: Write bytes from a buffer to a file descriptor.
*   **Header File**: `<unistd.h>`
*   **Signature**: `ssize_t write(int fd, const void *buf, size_t count);`
*   **Parameters**:
    *   `fd`: File descriptor to write to.
    *   `buf`: Buffer containing the data to write.
    *   `count`: Number of bytes to write.
*   **Return Value**: Number of bytes written, or `-1` on error.
*   **Why used in ShellX**: Used in the custom `cat` utility to output file content to stdout.
*   **Failure Conditions**: Returns `-1` if the descriptor is invalid (`EBADF`) or space is exhausted (`ENOSPC`).

#### `close()`
*   **Purpose**: Close a file descriptor.
*   **Header File**: `<unistd.h>`
*   **Signature**: `int close(int fd);`
*   **Parameters**:
    *   `fd`: File descriptor to close.
*   **Return Value**: Returns `0` on success, or `-1` on error.
*   **Why used in ShellX**: Used in the custom `cat` utility to free file descriptors.
*   **Failure Conditions**: Returns `-1` if the file descriptor is invalid (`EBADF`).

#### `mkdir()`
*   **Purpose**: Create a new directory.
*   **Header File**: `<sys/stat.h>`, `<sys/types.h>`
*   **Signature**: `int mkdir(const char *pathname, mode_t mode);`
*   **Parameters**:
    *   `pathname`: Path for the new directory.
    *   `mode`: Permissions applied to the new directory (modified by umask).
*   **Return Value**: Returns `0` on success, or `-1` on error.
*   **Why used in ShellX**: Used in the custom `mkdir` utility to create directories.
*   **Failure Conditions**: Returns `-1` if the folder already exists (`EEXIST`) or parent path does not exist (`ENOENT`).

#### `unlink()`
*   **Purpose**: Remove a directory entry (deletes a file name).
*   **Header File**: `<unistd.h>`
*   **Signature**: `int unlink(const char *pathname);`
*   **Parameters**:
    *   `pathname`: Path to the file to unlink.
*   **Return Value**: Returns `0` on success, or `-1` on error.
*   **Why used in ShellX**: Used in the custom `rm` utility to delete files.
*   **Failure Conditions**: Returns `-1` if the file is not found (`ENOENT`) or is a directory (`EISDIR`).

#### `opendir()`
*   **Purpose**: Open a directory stream for reading.
*   **Header File**: `<dirent.h>`, `<sys/types.h>`
*   **Signature**: `DIR *opendir(const char *name);`
*   **Parameters**:
    *   `name`: Path to the target directory.
*   **Return Value**: Pointer to the directory stream, or `NULL` on error.
*   **Why used in ShellX**: Used in the custom `ls` utility to open directory streams.
*   **Failure Conditions**: Returns `NULL` if the directory does not exist (`ENOENT`) or is not a directory (`ENOTDIR`).

#### `readdir()`
*   **Purpose**: Read directory entries from a directory stream.
*   **Header File**: `<dirent.h>`
*   **Signature**: `struct dirent *readdir(DIR *dirp);`
*   **Parameters**:
    *   `dirp`: Pointer to the directory stream.
*   **Return Value**: Pointer to a `struct dirent` representing the next entry, or `NULL` at the end of the directory or on error.
*   **Why used in ShellX**: Used in the custom `ls` utility to read filenames.
*   **Failure Conditions**: Returns `NULL` on error.

#### `access()`
*   **Purpose**: Check user permissions for a file.
*   **Header File**: `<unistd.h>`
*   **Signature**: `int access(const char *pathname, int mode);`
*   **Parameters**:
    *   `pathname`: Path to the file.
    *   `mode`: Permission checks (e.g. `X_OK` to check execute permissions).
*   **Return Value**: Returns `0` if the check succeeds, or `-1` if the check fails.
*   **Why used in ShellX**: Used in the dispatcher to verify that an external command exists and is executable before calling `fork()`.
*   **Failure Conditions**: Returns `-1` if the file is not found (`ENOENT`) or lacks execution permissions (`EACCES`).

---

## 7. Command Reference Specification

### 7.1 Built-in Commands

#### `pwd`
*   **Purpose**: Prints the absolute path of the current working directory to standard output.
*   **Syntax**: `pwd`
*   **Options**: None.
*   **Corner Cases**: Invoking `pwd` with arguments prints an error.
*   **Example**:
    ```
    shellx> pwd
    /Users/legend27648/agy_project/shellx
    ```

#### `cd`
*   **Purpose**: Change the shell process working directory.
*   **Syntax**: `cd <path>`
*   **Options**: None.
*   **Corner Cases**: Missing arguments or too many arguments print errors.
*   **Examples**:
    ```
    shellx> cd src
    shellx> cd
    cd: missing operand
    shellx> cd folder1 folder2
    cd: too many arguments
    ```

#### `echo`
*   **Purpose**: Prints input arguments to stdout separated by spaces.
*   **Syntax**: `echo [arguments...]`
*   **Options**: None.
*   **Corner Cases**: Running `echo` with no arguments prints an empty newline.
*   **Example**:
    ```
    shellx> echo Operating Systems Concept
    Operating Systems Concept
    ```

#### `clear`
*   **Purpose**: Clears the current terminal screen.
*   **Syntax**: `clear`
*   **Options**: None.
*   **Example**:
    ```
    shellx> clear
    ```

#### `exit`
*   **Purpose**: Exits the shell process.
*   **Syntax**: `exit`
*   **Options**: None.
*   **Example**:
    ```
    shellx> exit
    Universe Destroyed :)
    ```

---

### 7.2 Custom External Commands

External commands are binary files located in the `./commands/` folder. They run inside child processes created by `fork()` or within concurrent threads.

#### `ls`
*   **Purpose**: Lists the contents of the current directory.
*   **Syntax**: `ls [option]`
*   **Options**:
    *   `-a`: Include hidden files (filenames starting with `.`).
    *   `-l`: Annotate file types (`DIR` / `FILE`).
*   **Examples**:
    ```
    shellx> ls
    src
    include
    commands
    Makefile
    
    shellx> ls -l
    DIR  src
    DIR  include
    DIR  commands
    FILE Makefile
    ```

#### `cat`
*   **Purpose**: Concatenates and prints file contents to standard output.
*   **Syntax**: `cat [option] <filename>`
*   **Options**:
    *   `-n`: Number all output lines.
    *   `-E`: Append `$` at the end of each line.
*   **Examples**:
    ```
    shellx> cat t1.txt
    Hello World
    
    shellx> cat -n t1.txt
    1 Hello World
    ```

#### `date`
*   **Purpose**: Prints the current system date and time.
*   **Syntax**: `date [option]`
*   **Options**:
    *   `-u`: Print in Universal Coordinated Time (UTC).
    *   `-y`: Print only the current year.
*   **Examples**:
    ```
    shellx> date
    Tue Jun 30 15:23:14 2026
    
    shellx> date -y
    2026
    ```

#### `mkdir`
*   **Purpose**: Creates new directories.
*   **Syntax**: `mkdir [option] <dirname>`
*   **Options**:
    *   `-v`: Verbose mode (prints confirmation message upon creation).
    *   `-m`: Set secure permissions (`0700` - read, write, execute only for owner).
*   **Examples**:
    ```
    shellx> mkdir -v new_folder
    mkdir: created directory 'new_folder'
    ```

#### `rm`
*   **Purpose**: Removes files.
*   **Syntax**: `rm [option] <filename>`
*   **Options**:
    *   `-i`: Interactive mode (prompts user `y/n` before deletion).
    *   `-v`: Verbose mode (prints confirmation message explaining what was removed).
*   **Examples**:
    ```
    shellx> rm -v temp.txt
    removed 'temp.txt'
    ```

---

### 7.3 Thread Execution Mode (`&t`)
Appending `&t` to any external command executes the program inside a POSIX thread instead of a child process.

*   **Syntax**: `<command>&t [arguments]`
*   **Examples**:
    ```
    shellx> ls&t
    shellx> date&t -y
    shellx> cat&t -n t1.txt
    ```

---

## 8. Verification Matrix & Testing Strategy

The correctness of ShellX has been verified through a matrix of tests covering different input types.

### 8.1 Functional Verification

| Input Command | Expected Output | Status |
| :--- | :--- | :--- |
| `pwd` | Absolute path of current working directory | PASSED |
| `echo Unix ShellX` | `Unix ShellX` | PASSED |
| `cd ..` | Directory successfully changes to parent directory | PASSED |
| `ls` | List of non-hidden directory files | PASSED |
| `cat commands/file.txt` | Content of `commands/file.txt` printed | PASSED |
| `date` | System date and time printed | PASSED |
| `mkdir demo` | Folder `demo` created | PASSED |
| `rm file.txt` | File `file.txt` unlinked and removed | PASSED |
| `ls&t` | Directory files listed inside thread context | PASSED |
| `date&t` | Time printed inside thread context | PASSED |

### 8.2 Invalid Input Verification

| Input Command | Expected Output | Status |
| :--- | :--- | :--- |
| `pwd abc` | `pwd: too many arguments` | PASSED |
| `cd invalid_path` | `cd: No such file or directory` (from `perror`) | PASSED |
| `cat` | `cat: missing filename` | PASSED |
| `cat missing.txt` | `cat: cannot open file: No such file or directory` | PASSED |
| `mkdir` | `mkdir: missing operand` | PASSED |
| `mkdir demo` (existing) | `mkdir: cannot create directory: File exists` | PASSED |
| `rm` | `rm: missing operand` | PASSED |
| `rm missing.txt` | `rm: cannot remove: No such file or directory` | PASSED |
| `randomcommand` | `shellx: command not found: randomcommand` | PASSED |

### 8.3 Boundary Verification

| Boundary Test Case | Expected Behavior | Status |
| :--- | :--- | :--- |
| **Empty Input** (only `\n`) | Shell prompt re-renders without executing or crashing | PASSED |
| **Whitespace only** (spaces/tabs) | Shell prompt re-renders without executing or crashing | PASSED |
| **Excessive Spaces** | Extraneous delimiters trimmed; command parsed correctly | PASSED |
| **Argument Bound** (`ls a b c`) | Rejected with: `Too many arguments (max 2 supported)` | PASSED |
| **Token Bound** (> 64 tokens) | Shell truncates excess tokens to prevent memory corruption | PASSED |
| **EOF / Ctrl+D** | Shell prints `Bye!` and exits cleanly | PASSED |
| **Exit Command** | Shell prints `Universe Destroyed :)` and exits cleanly | PASSED |

### 8.4 Memory Leak Verification
Memory usage was monitored using Valgrind during test runs.

```bash
valgrind --leak-check=full --show-leak-kinds=all ./shellx
```

| Execution Path | Leak Type Checked | Result |
| :--- | :--- | :--- |
| **Input Reading** | `getline()` buffer leaks | Block freed on exit |
| **Tokenization** | `tokenize()` pointer allocation | List freed on loop continuation/exit |
| **Process Spawner** | Child process resource release | Reaped by parent `wait()`, no leak |
| **Thread Spawner** | Worker thread stack leak | Reaped by `pthread_join()`, no leak |

---

## 9. Robustness & Corner Case Mitigation Table

| Command | Corner Case / Threat | Mitigation Strategy |
| :--- | :--- | :--- |
| **`cd`** | No directory argument provided | Checks if `argc == 1` and stops execution before calling `chdir()`. |
| **`cd`** | Multiple target directories | Checks if `argc > 2` and stops execution before calling `chdir()`. |
| **`pwd`** | Extra arguments provided | Checks if `argc > 1` and stops execution before calling `getcwd()`. |
| **`pwd`** | Path length exceeds standard buffers | Allocates a buffer of size `PATH_MAX` (`4096` bytes). |
| **`echo`** | Running command without parameters | Checks if `argc == 1` and prints an empty newline. |
| **`ls`** | Directory listing permissions blocked | Handles null pointers returned by `opendir()` and outputs error messages. |
| **`cat`** | File descriptor depletion | Ensures that `close()` is called on all opened descriptors, including during read failures. |
| **`cat`** | Attempting to read directory contents | Checks `open` return value and rejects directory file descriptors. |
| **`mkdir`** | Creating an existing folder | Checks `mkdir()` return code and uses `perror` to report existing files. |
| **`rm`** | Removing folder directories | Prevents unlinking directories by validating directories and rejecting them. |
| **`exit`** | Open worker threads | Joins and terminates all thread instances before exiting. |

---

## 10. Design Assumptions & Hard Limits

1.  **Local Execution Path**: Custom external commands (`ls`, `cat`, `date`, `mkdir`, `rm`) must reside in the `./commands/` subdirectory relative to the run directory.
2.  **Argument Capping**: External utilities support a maximum of **two optional arguments** (total `argc <= 3`). Commands exceeding this limit are blocked by the dispatcher.
3.  **Token Capping**: The input parsing buffer restricts inputs to `64` tokens maximum (`MAX_TOKENS = 64`). Excess tokens are truncated.
4.  **POSIX Environment**: The codebase assumes a POSIX-compliant UNIX/Linux runtime with POSIX thread library support (`-pthread`).

---

## 11. Project Timeline & Milestones

The project was developed incrementally over a 10-day period:

*   **Day 1: Project Initialization**
    *   Established the folder layout (`src/`, `include/`, `commands/`, `experiments/`).
    *   Created `Makefile` to handle build automation.
*   **Day 2: System Call Research**
    *   Wrote `fork_01.c` and `fork_02.c` to test fork parameters and copy-on-write isolation.
*   **Day 3: Standard Process Control**
    *   Integrated the process spawner using `fork()`, `execl()`, and `wait(NULL)`.
*   **Day 4: Parser Architecture**
    *   Implemented `tokenize()` using thread-safe, reentrant `strtok_r` to split strings.
*   **Day 5: Built-in Command Layer**
    *   Implemented the internal handlers: `cd`, `pwd`, `echo`, and `clear`.
*   **Day 6: Command Router (Dispatcher)**
    *   Created `dispatcher.c` to handle path checking and direct inputs to built-in or external executors.
*   **Day 7: Custom External Utilities**
    *   Wrote and verified external command programs inside the `commands/` directory.
*   **Day 8: Thread Mode Execution**
    *   Developed the thread-based spawner using `pthread_create()`, `pthread_join()`, and `system()`.
*   **Day 9: Test Bed Verification**
    *   Created a test matrix to verify edge cases, bounds, and invalid inputs.
*   **Day 10: Code Quality Review**
    *   Checked for memory leaks using Valgrind, resolved compiler warnings, and finalized documentation.

---

## 12. Systems Programming Learning Outcomes

The development of ShellX provided practical experience with several core operating systems concepts:

*   **Process Lifecycles**: Understanding how the OS kernel schedules processes, clones page tables during `fork()`, replaces image segments via `exec()`, and prevents resource leaks using `wait()`.
*   **Virtual Memory Architecture**: Observing how the Memory Management Unit (MMU) manages address translation, allowing processes to run in isolated address spaces despite using identical virtual memory addresses.
*   **Thread Concurrency**: Understanding how threads share a process's heap and global variables, and how thread execution is synchronized using `pthread_join()`.
*   **System Call Interfaces**: Gaining experience with low-level POSIX and C library APIs, managing file descriptors, process tables, and directories.
*   **Modular Software Architecture**: Decoupling components (parsing, routing, executing) into separate modules to keep the codebase maintainable and testable.
*   **Defensive Design**: Developing code that checks return values and inputs to protect against buffer overflows, invalid pointers, and process table leaks.

---

## 13. Known Limitations & Roadmap

ShellX is designed to demonstrate core operating system concepts. It does not implement several features found in production shells:

*   **Pipes (`|`)**: No interprocess communication pipeline support. Commands cannot pass their standard output to the standard input of another command.
*   **I/O Redirection (`<`, `>`)**: Input/output redirection is not supported. All commands use standard input/output stream descriptors.
*   **Command History**: No history tracking or retrieval using arrow keys is implemented.
*   **Signal Propagation**: The shell does not catch signals like `Ctrl+C` (`SIGINT`) or `Ctrl+Z` (`SIGTSTP`). Sending an interrupt signal terminates the main shell process.
*   **Environment Variables**: Environment variable expansion (e.g. `$VAR`) is not supported.
*   **Job Control**: Background job processing is not implemented. The shell runs all processes synchronously, blocking until execution completes.
*   **Wildcard Expansion**: Globbing expansion patterns (e.g. `*`) are not supported.

---

## 14. Contributing & Code Style

### 14.1 Code Formatting
*   Indentations must use 4 spaces.
*   Function signatures must document all parameters and return value states.
*   Variable declarations must be defined at the start of blocks (conforming to early C99 standards).
*   All system call return codes must be checked for error conditions.

### 14.2 Development Pipeline
Before proposing changes, ensure that:
1. The code compiles without warnings: `make clean && make`.
2. All test cases in the verification matrix pass.
3. Memory leaks are checked using Valgrind.

---

## 15. License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

---

## 16. Support & Maintainers

*   **Hariom Kumar Bharti** - Sophomore, IIIT-Delhi
    *   GitHub: [@L9G9N0](https://github.com/L9G9N0)
    *   Contact: [hackerdc8287@gmail.com](mailto:hackerdc8287@gmail.com)

---

## 17. References

1.  *IEEE Std 1003.1 (POSIX.1-2008) Standard Specification.*
2.  Kerrisk, M. (2010). *The Linux Programming Interface: A Linux and UNIX System Programming Handbook*. No Starch Press.
3.  Silberschatz, A., Galvin, P. B., & Gagne, G. (2018). *Operating System Concepts*. Wiley.