CC = gcc
CFLAGS = -Wall -Wextra -g -O0 -pthread

TARGET = proxy
SOURCES = proxy.c cache.c http.c loader.c
HEADERS = cache.h http.h loader.h

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f $(TARGET)

.PHONY: all clean