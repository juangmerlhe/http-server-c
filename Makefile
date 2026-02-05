# Compiler and Flags
CC = gcc
CFLAGS = -Wall -Wextra -g

# Targets
TARGET = server
SRCS = src/Main.c src/Server.c
OBJS = $(SRCS:.c=.o)

# Main Build Rule
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Clean Rule (Deletes build files)
clean:
	rm -f $(TARGET) src/*.o
