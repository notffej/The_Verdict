
# THE VERDICT - Makefile
# CMSC 11 Machine Problem

CC = C:/raylib/w64devkit/bin/gcc.exe

TARGET = TheVerdict.exe

SRC = src/main.c src/game.c src/ui.c src/case_data.c

CFLAGS = -Iinclude
LDFLAGS = -Llib -lraylib -lopengl32 -lgdi32 -lwinmm

# Default target
all: $(TARGET)

# Compile the game
$(TARGET): $(SRC)
	$(CC) $(SRC) -o $(TARGET) $(CFLAGS) $(LDFLAGS)

# Run the game
run: $(TARGET)
	./$(TARGET)

# Delete compiled executable
clean:
	del $(TARGET)

.PHONY: all run clean
