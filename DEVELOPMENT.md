# ShellX Development Guide

This guide details the procedures for compiling, testing, and verifying the ShellX environment locally.

---

## 1. Setup & Tools

To set up ShellX on a Linux or macOS machine, ensure the following tools are installed:
- **C Compiler**: GCC or Clang.
- **Build Tool**: GNU Make.
- **Libraries**: POSIX Threads library (`libpthread` - included by default on Unix-like platforms).

---

## 2. Compilation Flow

Compile the project by running `make` in the root directory:
```bash
make
```

### Build Commands Reference
- **Compile Core Shell & Command Utilities**:
  ```bash
  make
  ```
- **Remove Object Files and Executables**:
  ```bash
  make clean
  ```
- **Recompile from Scratch**:
  ```bash
  make clean && make
  ```

---

## 3. Running Verification Sandboxes

The `experiments/` folder contains standalone scripts to verify process and thread behaviors.

### 3.1 Compiling and Running Process Creation Sandboxes
To verify copy-on-write page table mapping and process cloning:
```bash
gcc -Wall -Wextra -Wpedantic -g -o fork_test experiments/fork_02.c
./fork_test
rm -f fork_test
```

### 3.2 Compiling and Running Thread Creation Sandboxes
To verify thread ID spaces and memory segment sharing:
```bash
gcc -Wall -Wextra -Wpedantic -g -pthread -o thread_test experiments/thread_03.c
./thread_test
rm -f thread_test
```

---

## 4. Manual Testing Script

Use these verification commands inside the shell environment to verify correct command handling:

```bash
# 1. Start the shell
./shellx

# 2. Verify internal commands
pwd
echo Hello World
cd commands
pwd
cd ..
pwd

# 3. Verify external command process creation (standard mode)
mkdir test_dir
ls
cat commands/file.txt
rm test_dir

# 4. Verify external command thread execution (using &t suffix)
ls&t
mkdir&t test_dir
ls
rm&t test_dir

# 5. Verify input validation (error handling)
cd
cd dir1 dir2
pwd extra
cat
rm
ls arg1 arg2 arg3

# 6. Exit the shell
exit
```
