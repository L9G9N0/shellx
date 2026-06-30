# Contributing to ShellX

Thank you for your interest in contributing to ShellX! To ensure a smooth process, please follow the guidelines below.

---

## 1. Code Style Guidelines

- **Standard C99**: All code must conform to the C99 language standard. Avoid using compiler-specific extensions to maintain portability.
- **Variable Declarations**: Declare variables at the top of code blocks (conforming to early C standards).
- **POSIX API Standards**: Use POSIX-compliant system calls. Check all return values and handle failures using `perror()`.
- **Formatting**: Use 4 spaces for indentation. Keep lines clean and readable.

---

## 2. Development Workflow

1. **Fork the Repository**: Create a fork of this repository on your GitHub account.
2. **Clone Locally**: Clone your fork to your development machine:
   ```bash
   git clone https://github.com/L9G9N0/shellx.git
   cd shellx
   ```
3. **Create a Feature Branch**: Use a descriptive name for your branch:
   ```bash
   git checkout -b feat/add-quoted-arguments
   ```
4. **Implement and Test**: Write your code and verify it compiles without warnings:
   ```bash
   make clean && make
   ```
5. **Run Manual Verifications**: Refer to the manual testing steps in `DEVELOPMENT.md`.

---

## 3. Pull Request Guidelines

Before opening a pull request, ensure:
- The project compiles without warnings on your target system.
- All new files contain clean, documented code comments.
- Your commit messages follow the project's commit style (e.g. `feat: ...`, `fix: ...`, `docs: ...`).
- You have verified your code changes against common edge cases.
