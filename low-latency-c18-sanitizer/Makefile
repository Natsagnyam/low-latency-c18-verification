CC = gcc
# -no-pie and -fno-PIE stabilize the memory map so ThreadSanitizer's shadow memory functions perfectly
CFLAGS = -std=c18 -O2 -g -Wall -Wextra -Iinclude -march=native -pthread -fsanitize=thread -fno-PIE -no-pie

TARGET = c18_sanitizer_engine

all: $(TARGET)

$(TARGET): src/packet_pipeline.c src/main.c
	$(CC) $(CFLAGS) -o $(TARGET) src/packet_pipeline.c src/main.c

run:
	setarch $$(uname -m) -R ./c18_sanitizer_engine
	
clean:
	rm -f src/*.o $(TARGET)

.PHONY: all clean