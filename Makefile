# --- Variables ---
CC = gcc
CFLAGS = -Wall -Wextra -g
INCLUDES = -I./include

# Directories
SRC_DIR = src
INC_DIR = include
OBJ_DIR = bin/obj
BIN_DIR = bin

# Find all .c files in the src directory automatically
SRCS = $(wildcard $(SRC_DIR)/*.c)

# Create a list of .o files that correspond to the .c files
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))

# The final executable name
TARGET = $(BIN_DIR)/netsim

# --- Targets ---

# 'all' is the default target when you just type 'make'
all: directories $(TARGET)

# Rule to link the object files into the final executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Rule to compile .c files into .o files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

# Create the obj and bin directories if they don't exist
directories:
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(BIN_DIR)

# Clean up build files (useful before a fresh build)
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR)

# Helper to build and run the program immediately
run: all
	./$(TARGET)

# Helper to run the program through Valgrind to check for memory leaks!
valgrind: all
	valgrind --leak-check=full --track-origins=yes ./$(TARGET)

# Tell Make that these aren't actual files to build
.PHONY: all clean directories run valgrind