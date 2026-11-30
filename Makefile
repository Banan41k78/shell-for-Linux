CC = gcc
CFLAGS = -g -Wall -Wextra
LDLIBS = -lrt -pthread
TARGET = myshell
SRCS = main.c input_server.c exec_interactive.c exec_noninteractive.c \
       history_server.c output_server.c parser.c builtins.c ipc.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LDLIBS)

%.o: %.c protocol.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean run
