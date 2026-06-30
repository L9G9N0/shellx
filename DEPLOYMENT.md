# ShellX Deployment & Distribution Guide

This document describes how to package, distribute, and execute the ShellX workspace across different platforms.

---

## 1. Production Target Environments

ShellX compiles and runs on Unix-like operating systems conforming to standard POSIX specification guidelines:
- **Primary OS**: GNU/Linux (Ubuntu 18.04+, Debian 10+, CentOS 8+).
- **Secondary OS**: Apple macOS (Mojave 10.14+).

---

## 2. Docker Containerization

To ensure consistent builds across different development platforms (such as Windows host machines), we recommend building inside a Docker container.

### 2.1 Dockerfile Implementation
Create a `Dockerfile` in the root of the project:

```dockerfile
FROM alpine:3.18

# Install build dependencies
RUN apk add --no-cache gcc make libc-dev musl-dev

# Set workspace
WORKDIR /app

# Copy repository source code
COPY . .

# Compile binaries
RUN make clean && make

# Start the Shell environment
CMD ["./shellx"]
```

### 2.2 Container Build and Run Instructions
Run these commands to build and start the container:

1. **Build Container Image**:
   ```bash
   docker build -t shellx:latest .
   ```
2. **Execute Interactive Shell**:
   ```bash
   docker run -it --name shellx_instance shellx:latest
   ```
3. **Clean Up Container**:
   ```bash
   docker rm shellx_instance
   ```

---

## 3. Distribution Packaging

To package ShellX for distribution:
1. Ensure the repository is clean of object files and binaries:
   ```bash
   make clean
   ```
2. Create a compressed archive of the workspace directory:
   ```bash
   tar -czf shellx_release.tar.gz -C .. shellx
   ```
3. Distribute the `shellx_release.tar.gz` package. To extract and run the package on the destination target machine:
   ```bash
   tar -xzf shellx_release.tar.gz
   cd shellx
   make
   ./shellx
   ```
