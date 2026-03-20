CC = gcc
CFLAGS = -Wall -pthread
TARGET = Web_server

all: $(TARGET)

$(TARGET): Web_server.c
	$(CC) $(CFLAGS) -o $(TARGET) Web_server.c

clean:
	rm -f $(TARGET)