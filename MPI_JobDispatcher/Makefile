MPICC ?= mpicc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2

TARGET := dispatcher
SOURCES := src/main.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SOURCES)
	$(MPICC) $(CFLAGS) -o $@ $(SOURCES)

clean:
	rm -f $(TARGET) src/*.o
