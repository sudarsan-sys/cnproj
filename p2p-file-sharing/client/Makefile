# Client Makefile for P2P File Sharing System

# Compiler settings
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -g
INCLUDES = -I../common/src -I./src
LIBS = -lpthread -lssl -lcrypto

# Directories
SRC_DIR = ./src
BUILD_DIR = ../build/client
BIN_DIR = ../bin
COMMON_DIR = ../common

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.cpp)
COMMON_SOURCES = $(wildcard $(COMMON_DIR)/src/*.cpp)

# Object files
OBJECTS = $(SOURCES:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)
COMMON_OBJECTS = $(COMMON_SOURCES:$(COMMON_DIR)/src/%.cpp=../build/common/%.o)

# Executable
EXECUTABLE = $(BIN_DIR)/client

# Default target
all: $(EXECUTABLE)

# Create build directory
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# Build client executable
$(EXECUTABLE): $(OBJECTS) $(COMMON_OBJECTS) | $(BUILD_DIR)
	@echo "Building client executable..."
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)
	@echo "Client built successfully: $@"

# Compile client objects
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Clean build artifacts
clean:
	@echo "Cleaning client build artifacts..."
	rm -rf $(BUILD_DIR)
	@echo "Client clean completed."

# Run client with default parameters
run: $(EXECUTABLE)
	@echo "Starting client..."
	@echo "Usage: $(EXECUTABLE) -t <tracker_host:port> -p <peer_port> -u <user_id> -w <password>"
	@echo "Example: $(EXECUTABLE) -t localhost:8080 -p 9090 -u alice -w password123"

# Debug build
debug: CXXFLAGS += -DDEBUG -g3
debug: clean $(EXECUTABLE)

# Release build
release: CXXFLAGS += -DNDEBUG -O3
release: clean $(EXECUTABLE)

# Install client
install: $(EXECUTABLE)
	@echo "Installing client..."
	@mkdir -p /usr/local/bin
	@cp $(EXECUTABLE) /usr/local/bin/p2p-client
	@echo "Client installed successfully."

# Uninstall client
uninstall:
	@echo "Uninstalling client..."
	@rm -f /usr/local/bin/p2p-client
	@echo "Client uninstalled successfully."

# Help target
help:
	@echo "Client Makefile for P2P File Sharing System"
	@echo ""
	@echo "Available targets:"
	@echo "  all      - Build client executable (default)"
	@echo "  clean    - Remove build artifacts"
	@echo "  run      - Show client usage information"
	@echo "  debug    - Build with debug flags"
	@echo "  release  - Build optimized release"
	@echo "  install  - Install client to /usr/local/bin"
	@echo "  uninstall- Remove client from /usr/local/bin"
	@echo "  help     - Show this help message"

# Phony targets
.PHONY: all clean run debug release install uninstall help
