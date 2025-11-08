CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -pthread
LIBS = -lresolv -lpthread

TARGET = scandomains
SOURCES = scandomains.c

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCES) $(LIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
