CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic
THREAD_FLAGS = -pthread

TARGET = elevator-simulation
BUILD_DIR = build

SOURCES = src/main.c src/simulation.c
OBJECTS = $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS = $(OBJECTS:.o=.d)

PASSENGERS ?= 5

.PHONY: all run test clean

test: $(TARGET)
	sh tests/test_simulation.sh

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(THREAD_FLAGS) $(OBJECTS) -o $@

$(BUILD_DIR)/%.o: src/%.c
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $(THREAD_FLAGS) -MMD -MP -c $< -o $@

run: $(TARGET)
	./$(TARGET) $(PASSENGERS)

clean:
	rm -rf $(BUILD_DIR)
	rm -f $(TARGET)

-include $(DEPS)