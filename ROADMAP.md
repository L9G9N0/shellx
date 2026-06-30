# ShellX Roadmap

This document outlines planned features, system enhancements, and architectural optimizations for the ShellX project.

---

## Phase 1: Robust Input & String Parsing (Short Term)

### 1.1 Quoted Arguments Support
- **Goal**: Allow space characters inside parameters (e.g., `mkdir "New Folder"`).
- **Implementation**: Update the parser module to support string segments enclosed in double or single quotes rather than relying solely on space and tab delimiters.

### 1.2 Path Resolution Engine
- **Goal**: Enable resolving relative paths (like `../` and `./`) inside commands rather than restricting them to local directories.

---

## Phase 2: Pipeline Redirection & Stream Control (Medium Term)

### 2.1 File Descriptor Redirection
- **Goal**: Add support for standard stream redirection using `<` and `>` operator flags.
- **Implementation**: Use the `dup2()` system call to duplicate file descriptor tables in child processes, redirecting standard input or output to files.

### 2.2 Shell Pipeline Chains
- **Goal**: Allow chaining commands together using standard pipes (e.g. `ls | cat`).
- **Implementation**: Implement interprocess communication using the `pipe()` system call to connect the stdout of one process to the stdin of another.

---

## Phase 3: Advanced Job Management (Long Term)

### 3.1 Background Execution
- **Goal**: Run commands asynchronously using the `&` suffix.
- **Implementation**: Modify the shell dispatcher to skip blocking on `wait()` for background commands, keeping a list of background job structures.

### 3.2 Signal Interception
- **Goal**: Support interrupting child tasks gracefully using `Ctrl+C` without crashing the parent shell.
- **Implementation**: Configure signal handlers via `sigaction()` to catch `SIGINT` and `SIGTSTP`, routing signals to the active child process group.
