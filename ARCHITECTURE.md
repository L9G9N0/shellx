# ShellX Architecture

This document describes the low-level architectural decisions, process models, memory maps, and execution lifecycles implemented in the ShellX environment.

---

## 1. Process vs. Thread Execution Models

ShellX implements two execution environments, illustrating the trade-offs between process space isolation and thread space concurrency.

```
                  ┌──────────────────────────────────────────┐
                  │          ShellX Main Process             │
                  │  (PID: 45212, virtual space isolated)    │
                  └────────────────────┬─────────────────────┘
                                       │
                ┌──────────────────────┴──────────────────────┐
                ▼                                             ▼
     Process Execution Mode                        Thread Execution Mode
   (Normal command execution)                     (Triggered via cmd&t)
                │                                             │
      Calls fork() system call                     Calls pthread_create()
                │                                             │
   ┌────────────┴────────────┐                  ┌─────────────┴─────────────┐
   ▼                         ▼                  ▼                           ▼
Parent Process            Child Process      Main Thread                 Worker Thread
- Blocks on wait()        - execl() replaces - blocks on join()          - system() runs
- isolated memory         - new space maps   - shared variables          - shared space
```

### 1.1 Process Model (Standard Execution)
Standard command execution uses process spawning:
1. **`fork()` System Call**: Clones the parent shell process. The kernel duplicates the page tables, file descriptor tables, and process context. Under copy-on-write (COW) optimization, physical memory is shared until a modification is made.
2. **`execl()` Execution**: The child process immediately calls `execl()` to load the custom utility from the `./commands/` directory. This overwrites the text, data, heap, and stack segments with the new binary image.
3. **`wait()` Synchronization**: The parent process blocks on `wait(NULL)` until the child process returns an exit status. This prevents zombie processes and keeps console I/O serialized.

### 1.2 Thread Model (`&t` Execution)
Concurrency is demonstrated through the thread-based runner:
1. **`pthread_create()`**: Spins a lightweight worker thread within the same process context. The thread shares the text segment, global data, heap, and file descriptors of the parent process, but maintains its own stack.
2. **`system()` Execution**: The worker thread executes the command command-line string using the standard `system()` library call, wrapping it under a standard shell runner.
3. **`pthread_join()` Synchronization**: The main shell thread calls `pthread_join()`, blocking until the worker thread finishes execution.

---

## 2. Memory Space Isolation

Experiments in the `experiments/` folder verify how the operating system manages memory spaces.

### 2.1 Copy-on-Write Verification (`experiments/fork_02.c`)
During process duplication, the kernel duplicates page tables rather than copy memory frames. Both pages point to the same physical frames. If either process attempts to write to a page, a page fault triggers, and the kernel allocates a new physical frame.

```
Parent Page Table [0x7ff...] ───┐
                                 ├─► Physical Frame A (x = 10, Read-Only)
Child Page Table  [0x7ff...] ───┘

[Action: Child writes x = 100]

Child Page Table  [0x7ff...] ─────► Physical Frame B (x = 100, Read-Write)
```

### 2.2 Thread Shared Address Space (`experiments/thread_03.c`)
Threads execute inside the same virtual address space. Modifications to global variables in the data segment or allocations in the heap made by a worker thread are instantly visible to the parent thread without memory copying.

---

## 3. Command Lifecycle

```
    [User Input String]
             │
             ▼
    [strtok_r delimiters] ──► Token Pointer Array (char *argv[])
             │
             ▼
    [dispatcher.c Routing]
             │
    ┌────────┴────────┐
    ▼                 ▼
[Builtin Match]    [External Match]
(cd, pwd, echo)    (access ./commands/cmd X_OK)
    │                 │
    │        ┌────────┴────────┐
    │        ▼                 ▼
    │     [&t Mode]       [Process Mode]
    │    system() via     fork() and execl()
    │    pthread_create    in child process
    ▼        │                 │
 ┌───────────┴─────────────────┴───────────┐
 │       stdout/stderr Streams             │
 └─────────────────────────────────────────┘
```

---

## 4. Architectural Constraints & Design Decisions

### 4.1 Sandboxed Execution Path
To keep the host OS protected during execution, ShellX does not load system binaries from global environment variables (e.g. `/bin/ls` or `/bin/rm`). Instead, the dispatcher resolves commands to `./commands/<command_name>`, restricting command executions to the compiled binaries inside the local `commands/` directory.

### 4.2 Static Token Max Boundary
To prevent stack overflows during parsing, the token size limit is fixed at `MAX_TOKENS = 64`. Any command input exceeding this bound is truncated to safeguard the shell process's internal structures.
