# ShellX Release Guidelines

This document outlines the step-by-step release process for tagging and publishing new versions of ShellX.

---

## 1. Versioning Standard

ShellX uses [Semantic Versioning 2.0.0](https://semver.org/):
- **MAJOR version (`X.0.0`)**: Backwards-incompatible API or command contract changes (e.g. changing input token limits or removing external commands).
- **MINOR version (`0.Y.0`)**: Backward-compatible feature additions (e.g. adding new built-in commands or supporting argument quotes).
- **PATCH version (`0.0.Z`)**: Backward-compatible bug fixes and optimizations (e.g. fixing parser errors or memory leaks).

---

## 2. Release Steps

Before releasing a new version, follow these steps to verify quality:

### Step 2.1 Code Review & Formatting Checks
Verify that:
- Code compiles without compiler warnings on both GCC and Clang.
- Memory leaks are checked and resolved.
- Header definitions in `include/` match implementation source files in `src/`.

### Step 2.2 Verification of Tests
1. Run the test matrix defined in `README.md`.
2. Verify all internal commands (`cd`, `pwd`, `echo`, `clear`) handle edge cases correctly.
3. Verify external commands (`ls`, `cat`, `mkdir`, `rm`, `date`) operate properly in both fork/exec and thread modes.

### Step 2.3 Tagging a Release in Git
Once checks are complete, tag the commit:

1. **Tag the Release**:
   ```bash
   git tag -a v2.0.0 -m "Release version 2.0.0"
   ```
2. **Push the Tag to GitHub**:
   ```bash
   git push origin v2.0.0
   ```

---

## 3. Post-Release Tasks

After publishing a release:
- Update the `CHANGELOG.md` file to reflect the changes in the new version.
- Create a GitHub release entry with a summary of the release notes.
