CC = gcc
CFLAGS = -Wall -Wextra -Werror -std=c11 -O2
TARGET = server
SRC = server.c

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)

