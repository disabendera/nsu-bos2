CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread

all: main

main: main.o sync.o
	$(CC) $(CFLAGS) main.o sync.o -o main

main.o: main.c sync.h
	$(CC) $(CFLAGS) -c main.c -o main.o

sync.o: sync.c sync.h
	$(CC) $(CFLAGS) -c sync.c -o sync.o

clean:
	rm -f main *.o

.PHONY: all clean