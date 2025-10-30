# Tracker Makefile for P2P File Sharing System

# Compiler settings
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -g
INCLUDES = -I../common/src -I./src
LIBS = -lpthread -lssl -lcrypto

# Directories
SRC_DIR = ./src
BUILD_DIR = ../build/tracker
BIN_DIR = ../bin
COMMON_DIR = ../common

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.cpp)
COMMON_SOURCES = $(wildcard $(COMMON_DIR)/src/*.cpp)

# Object files
OBJECTS = $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)
COMMON_OBJECTS = $(COMMON_SOURCES:$(COMMON_DIR)/src/%.cpp=../build/common/%.o)

# Executable
EXECUTABLE = $(BIN_DIR)/tracker

# Default target
all: $(EXECUTABLE)

# Create build directory
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# Build tracker executable
$(EXECUTABLE): $(OBJECTS) $(COMMON_OBJECTS) | $(BUILD_DIR)
	@echo "Building tracker executable..."
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)
	@echo "Tracker built successfully: $@"

# Compile tracker objects
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Clean build artifacts
clean:
	@echo "Cleaning tracker build artifacts..."
	rm -rf $(BUILD_DIR)
	@echo "Tracker clean completed."

# Run tracker with default port
run: $(EXECUTABLE)
	@echo "Starting tracker server on port 8080..."
	$(EXECUTABLE) 8080

# Run tracker on custom port
run-port: $(EXECUTABLE)
	@echo "Starting tracker server on port $(PORT)..."
	$(EXECUTABLE) $(PORT)

# Debug build
debug: CXXFLAGS += -DDEBUG -g3
debug: clean $(EXECUTABLE)

# Release build
release: CXXFLAGS += -DNDEBUG -O3
release: clean $(EXECUTABLE)

# Install tracker
install: $(EXECUTABLE)
	@echo "Installing tracker..."
	@mkdir -p /usr/local/bin
	@cp $(EXECUTABLE) /usr/local/bin/p2p-tracker
	@echo "Tracker installed successfully."

# Uninstall tracker
uninstall:
	@echo "Uninstalling tracker..."
	@rm -f /usr/local/bin/p2p-tracker
	@echo "Tracker uninstalled successfully."

# Help target
help:
	@echo "Tracker Makefile for P2P File Sharing System"
	@echo ""
	@echo "Available targets:"
	@echo "  all        - Build tracker executable (default)"
	@echo "  clean      - Remove build artifacts"
	@echo "  run        - Run tracker on port 8080"
	@echo "  run-port   - Run tracker on custom port (use PORT=port)"
	@echo "  debug      - Build with debug flags"
	@echo "  release    - Build optimized release"
	@echo "  install    - Install tracker to /usr/local/bin"
	@echo "  uninstall  - Remove tracker from /usr/local/bin"
	@echo "  help       - Show this help message"
	@echo ""
	@echo "Examples:"
	@echo "  make run           # Run on port 8080"
	@echo "  make run-port PORT=9000  # Run on port 9000"

# Phony targets
.PHONY: all clean run run-port debug release install uninstall help
