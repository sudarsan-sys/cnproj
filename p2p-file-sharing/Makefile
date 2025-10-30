# Main Makefile for P2P File Sharing System

# Compiler settings
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -g
INCLUDES = -I./common/src -I./tracker/src -I./client/src
LIBS = -lpthread -lssl -lcrypto

# Directories
COMMON_DIR = ./common
TRACKER_DIR = ./tracker
CLIENT_DIR = ./client
BUILD_DIR = ./build
BIN_DIR = ./bin
DATA_DIR = ./data

# Source files
COMMON_SOURCES = $(wildcard $(COMMON_DIR)/src/*.cpp)
TRACKER_SOURCES = $(wildcard $(TRACKER_DIR)/src/*.cpp)
CLIENT_SOURCES = $(wildcard $(CLIENT_DIR)/src/*.cpp)

# Object files
COMMON_OBJECTS = $(COMMON_SOURCES:$(COMMON_DIR)/src/%.cpp=$(BUILD_DIR)/common/%.o)
TRACKER_OBJECTS = $(TRACKER_SOURCES:$(TRACKER_DIR)/src/%.cpp=$(BUILD_DIR)/tracker/%.o)
CLIENT_OBJECTS = $(CLIENT_SOURCES:$(CLIENT_DIR)/src/%.cpp=$(BUILD_DIR)/client/%.o)

# Executables
TRACKER_EXEC = $(BIN_DIR)/tracker
CLIENT_EXEC = $(BIN_DIR)/client

# Default target
all: directories $(TRACKER_EXEC) $(CLIENT_EXEC)

# Create necessary directories
directories:
	@mkdir -p $(BUILD_DIR)/common
	@mkdir -p $(BUILD_DIR)/tracker
	@mkdir -p $(BUILD_DIR)/client
	@mkdir -p $(BIN_DIR)
	@mkdir -p $(DATA_DIR)/users
	@mkdir -p $(DATA_DIR)/groups
	@mkdir -p $(DATA_DIR)/files
	@mkdir -p $(DATA_DIR)/downloads
	@mkdir -p $(DATA_DIR)/shared_files
	@mkdir -p $(DATA_DIR)/logs
	@mkdir -p $(DATA_DIR)/temp

# Build tracker executable
$(TRACKER_EXEC): $(COMMON_OBJECTS) $(TRACKER_OBJECTS)
	@echo "Building tracker executable..."
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)
	@echo "Tracker built successfully: $@"

# Build client executable
$(CLIENT_EXEC): $(COMMON_OBJECTS) $(CLIENT_OBJECTS)
	@echo "Building client executable..."
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LIBS)
	@echo "Client built successfully: $@"

# Compile common objects
$(BUILD_DIR)/common/%.o: $(COMMON_DIR)/src/%.cpp
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile tracker objects
$(BUILD_DIR)/tracker/%.o: $(TRACKER_DIR)/src/%.cpp
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Compile client objects
$(BUILD_DIR)/client/%.o: $(CLIENT_DIR)/src/%.cpp
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Clean build artifacts
clean:
	@echo "Cleaning build artifacts..."
	rm -rf $(BUILD_DIR)
	rm -rf $(BIN_DIR)
	@echo "Clean completed."

# Clean all (including data)
clean-all: clean
	@echo "Cleaning all data..."
	rm -rf $(DATA_DIR)
	@echo "Clean all completed."

# Install system
install: all
	@echo "Installing P2P File Sharing System..."
	@mkdir -p /usr/local/bin
	@cp $(TRACKER_EXEC) /usr/local/bin/p2p-tracker
	@cp $(CLIENT_EXEC) /usr/local/bin/p2p-client
	@mkdir -p /etc/p2p
	@cp -r ./config/* /etc/p2p/
	@echo "Installation completed."

# Uninstall system
uninstall:
	@echo "Uninstalling P2P File Sharing System..."
	@rm -f /usr/local/bin/p2p-tracker
	@rm -f /usr/local/bin/p2p-client
	@rm -rf /etc/p2p
	@echo "Uninstallation completed."

# Run tracker
run-tracker: $(TRACKER_EXEC)
	@echo "Starting tracker server..."
	$(TRACKER_EXEC) 8080

# Run client (requires user input)
run-client: $(CLIENT_EXEC)
	@echo "Starting client (interactive mode)..."
	@echo "Usage: $(CLIENT_EXEC) -t <tracker_host:port> -p <peer_port> -u <user_id> -w <password>"
	@echo "Example: $(CLIENT_EXEC) -t localhost:8080 -p 9090 -u alice -w password123"

# Run system (tracker + web interface)
run-system: $(TRACKER_EXEC)
	@echo "Starting complete P2P system..."
	@./scripts/run_system.sh

# Build and run tests
test: all
	@echo "Running tests..."
	@cd tests && make test

# Generate documentation
docs:
	@echo "Generating documentation..."
	@doxygen Doxyfile 2>/dev/null || echo "Doxygen not found, skipping documentation generation"

# Package for distribution
package: clean all
	@echo "Creating distribution package..."
	@mkdir -p dist/p2p-file-sharing
	@cp -r bin dist/p2p-file-sharing/
	@cp -r config dist/p2p-file-sharing/
	@cp -r scripts dist/p2p-file-sharing/
	@cp -r docs dist/p2p-file-sharing/
	@cp -r web-frontend dist/p2p-file-sharing/
	@cp README.md dist/p2p-file-sharing/
	@cp Makefile dist/p2p-file-sharing/
	@cd dist && tar -czf p2p-file-sharing.tar.gz p2p-file-sharing/
	@echo "Package created: dist/p2p-file-sharing.tar.gz"

# Development targets
debug: CXXFLAGS += -DDEBUG -g3
debug: all

release: CXXFLAGS += -DNDEBUG -O3
release: clean all

# Static analysis
analyze:
	@echo "Running static analysis..."
	@cppcheck --enable=all --std=c++17 --suppress=missingIncludeSystem \
		$(COMMON_DIR)/src $(TRACKER_DIR)/src $(CLIENT_DIR)/src

# Format code
format:
	@echo "Formatting code..."
	@find . -name "*.cpp" -o -name "*.h" | xargs clang-format -i 2>/dev/null || \
		echo "clang-format not found, skipping code formatting"

# Help target
help:
	@echo "P2P File Sharing System Makefile"
	@echo ""
	@echo "Available targets:"
	@echo "  all          - Build all components (default)"
	@echo "  clean        - Remove build artifacts"
	@echo "  clean-all    - Remove build artifacts and data"
	@echo "  install      - Install system to /usr/local"
	@echo "  uninstall    - Remove system from /usr/local"
	@echo "  run-tracker  - Run tracker server"
	@echo "  run-client   - Show client usage information"
	@echo "  run-system   - Run complete system (tracker + web)"
	@echo "  test         - Build and run tests"
	@echo "  docs         - Generate documentation"
	@echo "  package      - Create distribution package"
	@echo "  debug        - Build with debug flags"
	@echo "  release      - Build optimized release"
	@echo "  analyze      - Run static code analysis"
	@echo "  format       - Format source code"
	@echo "  help         - Show this help message"
	@echo ""
	@echo "Examples:"
	@echo "  make all                    # Build everything"
	@echo "  make run-tracker            # Start tracker on port 8080"
	@echo "  make run-system             # Start complete system"
	@echo "  make clean && make release  # Clean build optimized version"

# Phony targets
.PHONY: all clean clean-all install uninstall run-tracker run-client run-system test docs package debug release analyze format help directories
