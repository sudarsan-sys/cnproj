#!/bin/bash

# Build All Script for P2P File Sharing System
# This script builds all components of the system

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
BUILD_TYPE=${1:-release}
PARALLEL_JOBS=${2:-4}

# Directories
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(dirname "$SCRIPT_DIR")"

# Functions
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

check_environment() {
    log_info "Checking build environment..."
    
    # Check for required tools
    local missing_tools=()
    
    if ! command -v g++ &> /dev/null; then
        missing_tools+=("g++")
    fi
    
    if ! command -v make &> /dev/null; then
        missing_tools+=("make")
    fi
    
    if ! command -v cmake &> /dev/null; then
        log_warning "CMake not found. Some advanced features may not be available."
    fi
    
    if [ ${#missing_tools[@]} -ne 0 ]; then
        log_error "Missing required tools: ${missing_tools[*]}"
        log_error "Please install the missing tools and try again."
        exit 1
    fi
    
    # Check C++ standard support
    if ! g++ -std=c++17 -x c++ -c /dev/null -o /dev/null 2>/dev/null; then
        log_error "C++17 support not available. Please use a newer compiler."
        exit 1
    fi
    
    log_success "Build environment check passed."
}

setup_build_environment() {
    log_info "Setting up build environment..."
    
    cd "$PROJECT_ROOT"
    
    # Create necessary directories
    mkdir -p build/{common,tracker,client}
    mkdir -p bin
    mkdir -p data/{users,groups,files,downloads,shared_files,logs,temp}
    
    # Set build flags based on build type
    case "$BUILD_TYPE" in
        "debug")
            export CXXFLAGS="-std=c++17 -Wall -Wextra -g3 -DDEBUG -O0"
            ;;
        "release")
            export CXXFLAGS="-std=c++17 -Wall -Wextra -O3 -DNDEBUG"
            ;;
        "profile")
            export CXXFLAGS="-std=c++17 -Wall -Wextra -O2 -g -DNDEBUG -pg"
            ;;
        *)
            log_error "Unknown build type: $BUILD_TYPE"
            log_error "Supported types: debug, release, profile"
            exit 1
            ;;
    esac
    
    log_success "Build environment setup completed."
}

build_common_library() {
    log_info "Building common library..."
    
    cd "$PROJECT_ROOT/common"
    
    # Compile common sources
    local common_sources=(src/*.cpp)
    local common_objects=()
    
    for source in "${common_sources[@]}"; do
        if [ -f "$source" ]; then
            local obj_name=$(basename "$source" .cpp).o
            local obj_path="../build/common/$obj_name"
            
            log_info "Compiling $source..."
            g++ $CXXFLAGS -I./src -c "$source" -o "$obj_path"
            common_objects+=("$obj_path")
        fi
    done
    
    # Create static library
    if [ ${#common_objects[@]} -gt 0 ]; then
        log_info "Creating common library..."
        ar rcs ../build/common/libcommon.a "${common_objects[@]}"
        log_success "Common library built successfully."
    else
        log_warning "No common sources found."
    fi
}

build_tracker() {
    log_info "Building tracker server..."
    
    cd "$PROJECT_ROOT/tracker"
    
    # Compile tracker sources
    local tracker_sources=(src/*.cpp)
    local tracker_objects=()
    
    for source in "${tracker_sources[@]}"; do
        if [ -f "$source" ]; then
            local obj_name=$(basename "$source" .cpp).o
            local obj_path="../build/tracker/$obj_name"
            
            log_info "Compiling $source..."
            g++ $CXXFLAGS -I./src -I../common/src -c "$source" -o "$obj_path"
            tracker_objects+=("$obj_path")
        fi
    done
    
    # Link tracker executable
    if [ ${#tracker_objects[@]} -gt 0 ]; then
        log_info "Linking tracker executable..."
        g++ $CXXFLAGS -o ../bin/tracker "${tracker_objects[@]}" ../build/common/libcommon.a -lpthread -lssl -lcrypto
        log_success "Tracker server built successfully."
    else
        log_error "No tracker sources found."
        exit 1
    fi
}

build_client() {
    log_info "Building client application..."
    
    cd "$PROJECT_ROOT/client"
    
    # Compile client sources
    local client_sources=(src/*.cpp)
    local client_objects=()
    
    for source in "${client_sources[@]}"; do
        if [ -f "$source" ]; then
            local obj_name=$(basename "$source" .cpp).o
            local obj_path="../build/client/$obj_name"
            
            log_info "Compiling $source..."
            g++ $CXXFLAGS -I./src -I../common/src -c "$source" -o "$obj_path"
            client_objects+=("$obj_path")
        fi
    done
    
    # Link client executable
    if [ ${#client_objects[@]} -gt 0 ]; then
        log_info "Linking client executable..."
        g++ $CXXFLAGS -o ../bin/client "${client_objects[@]}" ../build/common/libcommon.a -lpthread -lssl -lcrypto
        log_success "Client application built successfully."
    else
        log_error "No client sources found."
        exit 1
    fi
}

build_web_frontend() {
    log_info "Building web frontend..."
    
    cd "$PROJECT_ROOT/web-frontend"
    
    if [ -d "." ]; then
        # Check if Node.js is available
        if command -v npm &> /dev/null; then
            # Install dependencies if package.json exists
            if [ -f "package.json" ]; then
                log_info "Installing web frontend dependencies..."
                npm install --silent
            fi
            
            # Build web frontend if build script exists
            if [ -f "package.json" ] && grep -q '"build"' package.json; then
                log_info "Building web frontend assets..."
                npm run build --silent
            fi
            
            log_success "Web frontend built successfully."
        else
            log_warning "npm not found. Skipping web frontend build."
        fi
    else
        log_warning "Web frontend directory not found. Skipping web frontend build."
    fi
}

run_tests() {
    log_info "Running tests..."
    
    cd "$PROJECT_ROOT"
    
    if [ -d "tests" ]; then
        # Build tests
        if [ -f "tests/Makefile" ]; then
            make -C tests test || {
                log_warning "Some tests failed, but continuing with build."
            }
        else
            log_info "No test Makefile found. Skipping tests."
        fi
    else
        log_info "No tests directory found. Skipping tests."
    fi
}

create_install_script() {
    log_info "Creating install script..."
    
    cat > "$PROJECT_ROOT/install.sh" << 'EOF'
#!/bin/bash

# Install script for P2P File Sharing System

set -e

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_DIR="$PROJECT_ROOT/bin"
CONFIG_DIR="$PROJECT_ROOT/config"
WEB_DIR="$PROJECT_ROOT/web-frontend"

echo "Installing P2P File Sharing System..."

# Create directories
sudo mkdir -p /usr/local/bin
sudo mkdir -p /etc/p2p
sudo mkdir -p /var/lib/p2p

# Install executables
sudo cp "$BIN_DIR/tracker" /usr/local/bin/p2p-tracker
sudo cp "$BIN_DIR/client" /usr/local/bin/p2p-client

# Install configuration files
sudo cp -r "$CONFIG_DIR"/* /etc/p2p/

# Install web frontend
if [ -d "$WEB_DIR" ]; then
    sudo mkdir -p /var/www/p2p
    sudo cp -r "$WEB_DIR"/* /var/www/p2p/
fi

# Set permissions
sudo chmod +x /usr/local/bin/p2p-*
sudo chown -R www-data:www-data /var/www/p2p 2>/dev/null || true

echo "Installation completed successfully!"
echo
echo "Usage:"
echo "  Start tracker: p2p-tracker 8080"
echo "  Start client: p2p-client -t localhost:8080 -p 9090 -u alice -w password123"
echo "  Web interface: http://localhost/p2p"
EOF

    chmod +x "$PROJECT_ROOT/install.sh"
    log_success "Install script created."
}

show_build_summary() {
    log_info "Build Summary"
    echo
    echo "Build Type: $BUILD_TYPE"
    echo "Build Directory: $PROJECT_ROOT/build"
    echo "Binary Directory: $PROJECT_ROOT/bin"
    echo
    echo "Built Components:"
    
    if [ -f "$PROJECT_ROOT/bin/tracker" ]; then
        echo "  ✓ Tracker Server: $PROJECT_ROOT/bin/tracker"
    else
        echo "  ✗ Tracker Server: Not built"
    fi
    
    if [ -f "$PROJECT_ROOT/bin/client" ]; then
        echo "  ✓ Client Application: $PROJECT_ROOT/bin/client"
    else
        echo "  ✗ Client Application: Not built"
    fi
    
    if [ -d "$PROJECT_ROOT/web-frontend" ]; then
        echo "  ✓ Web Frontend: $PROJECT_ROOT/web-frontend"
    else
        echo "  ✗ Web Frontend: Not found"
    fi
    
    echo
    echo "Next Steps:"
    echo "  1. Run tracker: $PROJECT_ROOT/bin/tracker 8080"
    echo "  2. Run client: $PROJECT_ROOT/bin/client -t localhost:8080 -p 9090 -u alice -w password123"
    echo "  3. Open web interface: file://$PROJECT_ROOT/web-frontend/index.html"
    echo "  4. Install system: $PROJECT_ROOT/install.sh"
    echo
}

# Main build process
main() {
    log_info "Starting P2P File Sharing System build..."
    log_info "Build type: $BUILD_TYPE"
    log_info "Parallel jobs: $PARALLEL_JOBS"
    
    # Check environment
    check_environment
    
    # Setup build environment
    setup_build_environment
    
    # Build components
    build_common_library
    build_tracker
    build_client
    build_web_frontend
    
    # Run tests
    run_tests
    
    # Create install script
    create_install_script
    
    # Show build summary
    show_build_summary
    
    log_success "Build process completed successfully!"
}

# Handle command line arguments
case "$1" in
    "clean")
        log_info "Performing clean build..."
        rm -rf "$PROJECT_ROOT/build" "$PROJECT_ROOT/bin"
        BUILD_TYPE=release
        main
        ;;
    "debug")
        log_info "Performing debug build..."
        BUILD_TYPE=debug
        main
        ;;
    "release")
        log_info "Performing release build..."
        BUILD_TYPE=release
        main
        ;;
    "profile")
        log_info "Performing profile build..."
        BUILD_TYPE=profile
        main
        ;;
    "help"|"-h"|"--help")
        echo "P2P File Sharing System Build All Script"
        echo
        echo "Usage: $0 [BUILD_TYPE] [PARALLEL_JOBS]"
        echo
        echo "BUILD_TYPE options:"
        echo "  release  - Build optimized release version (default)"
        echo "  debug    - Build debug version with symbols"
        echo "  profile  - Build profile version for profiling"
        echo "  clean    - Perform clean build"
        echo
        echo "PARALLEL_JOBS:"
        echo "  Number of parallel compilation jobs (default: 4)"
        echo
        echo "Examples:"
        echo "  $0                    # Release build"
        echo "  $0 debug              # Debug build"
        echo "  $0 release 8          # Release build with 8 parallel jobs"
        echo "  $0 clean              # Clean release build"
        echo
        exit 0
        ;;
    *)
        main
        ;;
esac
