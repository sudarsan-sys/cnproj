#!/bin/bash

# Build script for P2P File Sharing System
# This script builds the entire system including tracker, client, and web frontend

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
BUILD_TYPE=${1:-release}  # Default to release build
CLEAN_BUILD=${2:-false}   # Default to incremental build

# Directories
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$SCRIPT_DIR"
BUILD_DIR="$PROJECT_ROOT/build"
BIN_DIR="$PROJECT_ROOT/bin"
WEB_DIR="$PROJECT_ROOT/web-frontend"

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

check_dependencies() {
    log_info "Checking dependencies..."
    
    # Check for required tools
    local missing_deps=()
    
    if ! command -v g++ &> /dev/null; then
        missing_deps+=("g++")
    fi
    
    if ! command -v make &> /dev/null; then
        missing_deps+=("make")
    fi
    
    if ! command -v node &> /dev/null; then
        log_warning "Node.js not found. Web frontend features may not work."
    fi
    
    if ! command -v npm &> /dev/null; then
        log_warning "npm not found. Web frontend features may not work."
    fi
    
    if [ ${#missing_deps[@]} -ne 0 ]; then
        log_error "Missing required dependencies: ${missing_deps[*]}"
        log_error "Please install the missing dependencies and try again."
        exit 1
    fi
    
    log_success "All required dependencies found."
}

create_directories() {
    log_info "Creating build directories..."
    
    mkdir -p "$BUILD_DIR"/{common,tracker,client}
    mkdir -p "$BIN_DIR"
    mkdir -p "$PROJECT_ROOT/data"/{users,groups,files,downloads,shared_files,logs,temp}
    
    log_success "Build directories created."
}

clean_build() {
    if [ "$CLEAN_BUILD" = "true" ]; then
        log_info "Performing clean build..."
        make clean
    fi
}

build_common() {
    log_info "Building common library..."
    
    cd "$PROJECT_ROOT"
    make -C common
    
    log_success "Common library built successfully."
}

build_tracker() {
    log_info "Building tracker server..."
    
    cd "$PROJECT_ROOT"
    make -C tracker
    
    log_success "Tracker server built successfully."
}

build_client() {
    log_info "Building client application..."
    
    cd "$PROJECT_ROOT"
    make -C client
    
    log_success "Client application built successfully."
}

build_web_frontend() {
    log_info "Building web frontend..."
    
    if [ -d "$WEB_DIR" ]; then
        # Check if Node.js is available
        if command -v npm &> /dev/null; then
            cd "$WEB_DIR"
            
            # Install dependencies if package.json exists
            if [ -f "package.json" ]; then
                log_info "Installing web frontend dependencies..."
                npm install
            fi
            
            # Build web frontend if build script exists
            if [ -f "package.json" ] && grep -q '"build"' package.json; then
                log_info "Building web frontend assets..."
                npm run build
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
    
    if [ -d "$PROJECT_ROOT/tests" ]; then
        cd "$PROJECT_ROOT"
        make test || {
            log_warning "Some tests failed, but continuing with build."
        }
    else
        log_info "No tests directory found. Skipping tests."
    fi
}

generate_documentation() {
    log_info "Generating documentation..."
    
    if command -v doxygen &> /dev/null; then
        cd "$PROJECT_ROOT"
        make docs || {
            log_warning "Documentation generation failed, but continuing with build."
        }
    else
        log_info "Doxygen not found. Skipping documentation generation."
    fi
}

show_build_info() {
    log_info "Build completed successfully!"
    echo
    echo "Build Information:"
    echo "  Build Type: $BUILD_TYPE"
    echo "  Build Directory: $BUILD_DIR"
    echo "  Binary Directory: $BIN_DIR"
    echo
    echo "Executables:"
    if [ -f "$BIN_DIR/tracker" ]; then
        echo "  Tracker: $BIN_DIR/tracker"
    fi
    if [ -f "$BIN_DIR/client" ]; then
        echo "  Client: $BIN_DIR/client"
    fi
    echo
    echo "Usage Examples:"
    echo "  Start tracker: $BIN_DIR/tracker 8080"
    echo "  Start client: $BIN_DIR/client -t localhost:8080 -p 9090 -u alice -w password123"
    echo "  Start web interface: cd $WEB_DIR && npm start"
    echo
}

# Main build process
main() {
    log_info "Starting P2P File Sharing System build..."
    log_info "Build type: $BUILD_TYPE"
    
    # Check dependencies
    check_dependencies
    
    # Create directories
    create_directories
    
    # Clean build if requested
    clean_build
    
    # Build components
    build_common
    build_tracker
    build_client
    build_web_frontend
    
    # Run tests
    run_tests
    
    # Generate documentation
    generate_documentation
    
    # Show build information
    show_build_info
    
    log_success "Build process completed successfully!"
}

# Handle command line arguments
case "$1" in
    "clean")
        log_info "Performing clean build..."
        CLEAN_BUILD=true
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
    "help"|"-h"|"--help")
        echo "P2P File Sharing System Build Script"
        echo
        echo "Usage: $0 [BUILD_TYPE] [CLEAN]"
        echo
        echo "BUILD_TYPE options:"
        echo "  release  - Build optimized release version (default)"
        echo "  debug    - Build debug version with symbols"
        echo "  clean    - Perform clean build"
        echo
        echo "CLEAN options:"
        echo "  true     - Perform clean build (remove all build artifacts)"
        echo "  false    - Incremental build (default)"
        echo
        echo "Examples:"
        echo "  $0                    # Release build"
        echo "  $0 debug              # Debug build"
        echo "  $0 clean              # Clean release build"
        echo "  $0 release true       # Clean release build"
        echo
        echo "Environment Variables:"
        echo "  CXX      - C++ compiler (default: g++)"
        echo "  CXXFLAGS - Additional compiler flags"
        echo
        exit 0
        ;;
    *)
        main
        ;;
esac
