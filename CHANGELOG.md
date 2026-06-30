# Changelog

All notable changes to the ShellX project are documented in this file. The project follows [Semantic Versioning 2.0.0](https://semver.org/).

---

## [2.0.0] - 2026-06-30

### Added
- **Thread Concurrency Support**: Added thread-based execution mode suffix (`&t`) utilizing POSIX `pthread_create` and `pthread_join`.
- **System Command Wrapper**: Integrated system call wrapper for command runner threads.
- **Thread Verification Sandboxes**: Added verification test cases (`thread_01.c`, `thread_02.c`, `thread_03.c`) in the `experiments/` directory to document PID and global data sharing across threads.
- **Builtin Screen Control**: Added `clear` built-in utility.

### Changed
- **Output Stream Sync**: Configured prompt screen buffers with `fflush(stdout)` to prevent prompt synchronization delays.
- **Memory Management Cleanup**: Removed generated verification binaries from repository tracking.

---

## [1.0.0] - 2026-06-22

### Added
- **Core Process Engine**: Implemented main shell command interpreter loop with process spawning via `fork()`, `execl()`, and parent process synchronization via `wait()`.
- **Internal Shell Builtins**: Added `cd`, `pwd`, and `echo` built-in commands with argument validation.
- **Thread-safe Input Parser**: Added string tokenizer using reentrant `strtok_r`.
- **External Utilities Sandbox**: Created custom C implementations of standard UNIX utilities (`ls`, `cat`, `mkdir`, `rm`, `date`) sandboxed under the `./commands/` folder.
- **Process Verification Sandboxes**: Added verification programs (`fork_01.c`, `fork_02.c`) to verify process creation and copy-on-write memory address space behavior.
