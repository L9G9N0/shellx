# ShellX C API Reference

This document catalogs the internal function interfaces, parameter signatures, and component structures of the ShellX execution runtime.

---

## 1. Shell Initialization Module (`include/shell.h`)

### `start_shell`
```c
void start_shell(void);
```
- **Description**: Starts the main interactive command loop.
- **Process Flow**:
  1. Displays the `shellx> ` prompt and calls `fflush(stdout)`.
  2. Reads input using `getline()`.
  3. Parses input into tokens using `tokenize()`.
  4. Intercepts the `exit` command to break the loop.
  5. Routes valid tokens to `dispatch_command()`.
  6. Deallocates token pointers using `free_tokens()`.
- **Side Effects**: Reads from standard input and writes to standard output/error. Automatically allocates memory for the input line buffer.

---

## 2. Parser Module (`include/parser.h`)

### `tokenize`
```c
char **tokenize(char *line);
```
- **Description**: Parses a raw input string into an array of argument strings.
- **Parameters**:
  - `line`: A null-terminated input string (usually obtained from `getline()`).
- **Return Value**: A null-terminated array of string pointers (`char **`). Returns `NULL` if allocation fails.
- **Side Effects**: Modifies the input `line` string directly by writing null terminators (`\0`) in place of delimiters.

### `free_tokens`
```c
void free_tokens(char **tokens);
```
- **Description**: Frees the memory allocated for the token array pointers.
- **Parameters**:
  - `tokens`: A null-terminated array of string pointers.
- **Side Effects**: Releases memory allocated by `tokenize()`. Does not release the underlying string buffer (which is managed by `start_shell()`).

---

## 3. Dispatcher Module (`include/dispatcher.h`)

### `is_external_command`
```c
int is_external_command(char *command);
```
- **Description**: Checks if a command corresponds to an executable file inside the `./commands/` folder.
- **Parameters**:
  - `command`: The name of the command to check.
- **Return Value**: Returns `1` if the executable exists and has execute permissions, otherwise `0`.
- **Side Effects**: Queries the file system using the `access()` system call with the `X_OK` mode flag.

### `dispatch_command`
```c
void dispatch_command(int argc, char **tokens);
```
- **Description**: Routes commands to the appropriate execution handler (built-in, process fork/exec, or thread).
- **Parameters**:
  - `argc`: The number of valid arguments in the tokens array.
  - `tokens`: A null-terminated array of argument string pointers.
- **Side Effects**: May spawn new child processes or threads. Modifies string inputs to remove thread execution suffixes if detected.

---

## 4. Thread Executor Module (`include/thread.h`)

### `thread_function`
```c
void *thread_function(void *arg);
```
- **Description**: Entry function for worker threads.
- **Parameters**:
  - `arg`: A void pointer to the formatted command string.
- **Return Value**: Always returns `NULL`.
- **Side Effects**: Invokes the operating system shell using `system()`.

### `run_in_thread`
```c
void run_in_thread(char *full_command);
```
- **Description**: Spawns a worker thread to execute a command, blocking the main thread until it exits.
- **Parameters**:
  - `full_command`: The formatted command string to execute.
- **Side Effects**: Creates a new thread using `pthread_create()` and blocks execution using `pthread_join()`. Writes error messages to stderr if thread system calls fail.

---

## 5. Builtin Module (`include/builtin.h`)

### `builtin_pwd`
```c
void builtin_pwd(int argc, char *argv[]);
```
- **Description**: Displays the current working directory path.
- **Parameters**:
  - `argc`: The argument count (must be `1`).
  - `argv`: The argument array.
- **Side Effects**: Writes the current directory path to stdout. Prints error messages if the directory query fails or too many arguments are provided.

### `builtin_echo`
```c
void builtin_echo(int argc, char *argv[]);
```
- **Description**: Prints arguments separated by spaces.
- **Parameters**:
  - `argc`: The argument count.
  - `argv`: The argument array.
- **Side Effects**: Writes formatted output to stdout.

### `builtin_cd`
```c
int builtin_cd(int argc, char *argv[]);
```
- **Description**: Modifies the shell process's current working directory.
- **Parameters**:
  - `argc`: The argument count (must be `2`).
  - `argv`: The argument array, where `argv[1]` is the destination path.
- **Return Value**: Returns `0` on success, or `-1` on failure.
- **Side Effects**: Updates the working directory of the shell process using the `chdir()` system call.

### `builtin_clear`
```c
void builtin_clear(void);
```
- **Description**: Clears the console window.
- **Side Effects**: Clears the terminal screen by executing `system("clear")`.
