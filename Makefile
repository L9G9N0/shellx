# Compiler aur Flags
CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -g -pthread
INCLUDES = -Iinclude

# Source files aur Executables
SRC = src/main.c src/shell.c src/parser.c src/dispatcher.c src/builtin.c src/thread.c
OBJ = $(SRC:.c=.o)
TARGET = shellx

# Command programs
CMD_SRCS = commands/ls.c commands/cat.c commands/date.c commands/mkdir.c commands/rm.c
CMD_TARGETS = $(CMD_SRCS:.c=)

# Default target
all: $(TARGET) $(CMD_TARGETS)

# Shell build
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

# Commands build
commands/%: commands/%.c
	$(CC) $(CFLAGS) -o $@ $<

# General rule for .o files
%.o: %.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Cleanup
clean:
	rm -f src/*.o $(TARGET) $(CMD_TARGETS)

.PHONY: all clean