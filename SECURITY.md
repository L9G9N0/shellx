# ShellX Security Policy

This document defines the security boundaries, defensive programming strategies, and vulnerability reporting procedures implemented in ShellX.

---

## 1. Security Model & Boundaries

ShellX operates under a sandboxed command model. Unlike standard Unix shell environments that execute commands from the system's global environment paths (such as `/bin/` or `/usr/bin/`), ShellX limits execution of external commands to binaries inside the local `./commands/` directory.

```
       [User Input Command: cmd]
                   │
                   ▼
    [Check path: ./commands/cmd]
                   │
         ┌─────────┴─────────┐
         ▼ Yes               ▼ No
  Execute binary      Reject command
  (Fork/Exec)         (Print error)
```

This design keeps the host operating system's utilities isolated from execution. A user cannot invoke commands outside the `./commands/` directory structure, preventing unintended file access or system modifications.

---

## 2. Defensive Programming Practices

ShellX implements defensive mechanisms in its command loop and parser to protect the shell from exploitation vectors:

### 2.1 String Processing & Buffer Management
- **Dynamic Input Sizing**: The prompt uses the POSIX `getline()` library call to read input. This automatically resizes input line buffers dynamically, preventing buffer overflows from long inputs.
- **Path Formatting Safety**: All command paths are formatted using `snprintf` with strict size limit checks to prevent string termination overflows.
- **Thread-safe Parsing**: The input string tokenizer uses `strtok_r` instead of standard `strtok`, providing reentrant, thread-safe parsing and preventing race conditions or memory corruption during parallel thread execution.

### 2.2 Input Length & Parameter Capping
External utility command executions are strictly capped at `argc <= 3` (representing the binary command name plus up to two optional parameters):

```c
if (argc == 1) execl(path, tokens[0], NULL);
else if (argc == 2) execl(path, tokens[0], tokens[1], NULL);
else if (argc == 3) execl(path, tokens[0], tokens[1], tokens[2], NULL);
else {
    fprintf(stderr, "Too many arguments (max 2 supported)\n");
    exit(1);
}
```

This strict constraint prevents argument injection exploits and buffer overruns in the external binaries.

---

## 3. Reporting Vulnerabilities

If you discover a security vulnerability in ShellX (such as a parsing exploit or a way to bypass path sandboxing), please report it to the maintainers:
- **Lead Maintainer**: Hariom Kumar Bharti
- **Email**: [hackerdc8287@gmail.com](mailto:hackerdc8287@gmail.com)

*Note: Please do not open public Git issues for security-sensitive bugs.*
