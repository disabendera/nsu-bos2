CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread

all: main

main: main.o storage.o
	$(CC) $(CFLAGS) main.o storage.o -o main

main.o: main.c storage.h
	$(CC) $(CFLAGS) -c main.c -o main.o

storage.o: storage.c storage.h
	$(CC) $(CFLAGS) -c storage.c -o storage.o

clean:
	rm -f main *.o

.PHONY: all clean