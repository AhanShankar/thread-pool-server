CC = gcc
CFLAGS = -Wall -pthread
SRC_DIR = src
BUILD_DIR = build
SRC = $(SRC_DIR)/main.c $(SRC_DIR)/queue.c $(SRC_DIR)/logger.c $(SRC_DIR)/request_handler.c $(SRC_DIR)/threadpool_manager.c
OBJ = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRC))
TARGET = $(BUILD_DIR)/server

all: $(TARGET)

# Rule to build the final target
$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

# Rule to compile .c files to .o in the build directory
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR)
