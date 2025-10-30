#!/bin/bash

# Run System Script for P2P File Sharing System
# This script starts the complete system including tracker and web interface

set -e  # Exit on any error

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Configuration
TRACKER_PORT=${1:-8080}
WEB_PORT=${2:-3000}
LOG_LEVEL=${3:-info}

# Directories
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$SCRIPT_DIR"
BIN_DIR="$PROJECT_ROOT/bin"
WEB_DIR="$PROJECT_ROOT/web-frontend"
DATA_DIR="$PROJECT_ROOT/data"

# PID files
TRACKER_PID_FILE="$DATA_DIR/tracker.pid"
WEB_PID_FILE="$DATA_DIR/web.pid"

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

check_prerequisites() {
    log_info "Checking prerequisites..."
    
    # Check if binaries exist
    if [ ! -f "$BIN_DIR/tracker" ]; then
        log_error "Tracker binary not found: $BIN_DIR/tracker"
        log_error "Please run 'make all' or './build.sh' first."
        exit 1
    fi
    
    if [ ! -f "$BIN_DIR/client" ]; then
        log_error "Client binary not found: $BIN_DIR/client"
        log_error "Please run 'make all' or './build.sh' first."
        exit 1
    fi
    
    # Check if web frontend exists
    if [ ! -d "$WEB_DIR" ]; then
        log_warning "Web frontend not found: $WEB_DIR"
        log_warning "Web interface will not be available."
    fi
    
    # Check if ports are available
    if lsof -Pi :$TRACKER_PORT -sTCP:LISTEN -t >/dev/null 2>&1; then
        log_error "Port $TRACKER_PORT is already in use."
        log_error "Please choose a different port or stop the service using that port."
        exit 1
    fi
    
    if lsof -Pi :$WEB_PORT -sTCP:LISTEN -t >/dev/null 2>&1; then
        log_error "Port $WEB_PORT is already in use."
        log_error "Please choose a different port or stop the service using that port."
        exit 1
    fi
    
    log_success "Prerequisites check passed."
}

create_directories() {
    log_info "Creating necessary directories..."
    
    mkdir -p "$DATA_DIR"/{users,groups,files,downloads,shared_files,logs,temp}
    
    log_success "Directories created."
}

start_tracker() {
    log_info "Starting tracker server on port $TRACKER_PORT..."
    
    # Start tracker in background
    nohup "$BIN_DIR/tracker" "$TRACKER_PORT" > "$DATA_DIR/logs/tracker.log" 2>&1 &
    local tracker_pid=$!
    
    # Save PID
    echo $tracker_pid > "$TRACKER_PID_FILE"
    
    # Wait a moment for tracker to start
    sleep 2
    
    # Check if tracker is running
    if kill -0 $tracker_pid 2>/dev/null; then
        log_success "Tracker server started successfully (PID: $tracker_pid)"
    else
        log_error "Failed to start tracker server."
        log_error "Check logs: $DATA_DIR/logs/tracker.log"
        exit 1
    fi
}

start_web_interface() {
    if [ ! -d "$WEB_DIR" ]; then
        log_warning "Web frontend not available. Skipping web interface."
        return
    fi
    
    log_info "Starting web interface on port $WEB_PORT..."
    
    cd "$WEB_DIR"
    
    # Check if Node.js is available
    if command -v node &> /dev/null && command -v npm &> /dev/null; then
        # Install dependencies if needed
        if [ -f "package.json" ] && [ ! -d "node_modules" ]; then
            log_info "Installing web frontend dependencies..."
            npm install --silent
        fi
        
        # Start web server
        if [ -f "package.json" ] && grep -q '"start"' package.json; then
            # Use npm start script
            nohup npm start > "$DATA_DIR/logs/web.log" 2>&1 &
            local web_pid=$!
        else
            # Use simple HTTP server
            if command -v python3 &> /dev/null; then
                nohup python3 -m http.server "$WEB_PORT" > "$DATA_DIR/logs/web.log" 2>&1 &
                local web_pid=$!
            elif command -v python &> /dev/null; then
                nohup python -m SimpleHTTPServer "$WEB_PORT" > "$DATA_DIR/logs/web.log" 2>&1 &
                local web_pid=$!
            else
                log_warning "No suitable web server found. Web interface not started."
                return
            fi
        fi
        
        # Save PID
        echo $web_pid > "$WEB_PID_FILE"
        
        # Wait a moment for web server to start
        sleep 2
        
        # Check if web server is running
        if kill -0 $web_pid 2>/dev/null; then
            log_success "Web interface started successfully (PID: $web_pid)"
            log_info "Web interface available at: http://localhost:$WEB_PORT"
        else
            log_warning "Failed to start web interface."
            log_warning "Check logs: $DATA_DIR/logs/web.log"
        fi
    else
        log_warning "Node.js not found. Web interface not started."
    fi
}

show_system_info() {
    log_info "P2P File Sharing System is running!"
    echo
    echo "System Information:"
    echo "  Tracker Server: http://localhost:$TRACKER_PORT"
    echo "  Web Interface: http://localhost:$WEB_PORT"
    echo "  Data Directory: $DATA_DIR"
    echo "  Log Directory: $DATA_DIR/logs"
    echo
    echo "Usage Examples:"
    echo "  Start client: $BIN_DIR/client -t localhost:$TRACKER_PORT -p 9090 -u alice -w password123"
    echo "  View logs: tail -f $DATA_DIR/logs/tracker.log"
    echo "  Stop system: $0 stop"
    echo
    echo "Press Ctrl+C to stop the system"
}

setup_signal_handlers() {
    # Function to cleanup on exit
    cleanup() {
        log_info "Shutting down P2P File Sharing System..."
        
        # Stop tracker
        if [ -f "$TRACKER_PID_FILE" ]; then
            local tracker_pid=$(cat "$TRACKER_PID_FILE")
            if kill -0 $tracker_pid 2>/dev/null; then
                log_info "Stopping tracker server (PID: $tracker_pid)..."
                kill $tracker_pid
                wait $tracker_pid 2>/dev/null || true
            fi
            rm -f "$TRACKER_PID_FILE"
        fi
        
        # Stop web interface
        if [ -f "$WEB_PID_FILE" ]; then
            local web_pid=$(cat "$WEB_PID_FILE")
            if kill -0 $web_pid 2>/dev/null; then
                log_info "Stopping web interface (PID: $web_pid)..."
                kill $web_pid
                wait $web_pid 2>/dev/null || true
            fi
            rm -f "$WEB_PID_FILE"
        fi
        
        log_success "System shutdown completed."
        exit 0
    }
    
    # Set up signal handlers
    trap cleanup SIGINT SIGTERM
}

stop_system() {
    log_info "Stopping P2P File Sharing System..."
    
    # Stop tracker
    if [ -f "$TRACKER_PID_FILE" ]; then
        local tracker_pid=$(cat "$TRACKER_PID_FILE")
        if kill -0 $tracker_pid 2>/dev/null; then
            log_info "Stopping tracker server (PID: $tracker_pid)..."
            kill $tracker_pid
            wait $tracker_pid 2>/dev/null || true
            log_success "Tracker server stopped."
        fi
        rm -f "$TRACKER_PID_FILE"
    fi
    
    # Stop web interface
    if [ -f "$WEB_PID_FILE" ]; then
        local web_pid=$(cat "$WEB_PID_FILE")
        if kill -0 $web_pid 2>/dev/null; then
            log_info "Stopping web interface (PID: $web_pid)..."
            kill $web_pid
            wait $web_pid 2>/dev/null || true
            log_success "Web interface stopped."
        fi
        rm -f "$WEB_PID_FILE"
    fi
    
    log_success "System stopped successfully."
}

show_status() {
    log_info "P2P File Sharing System Status"
    echo
    
    # Check tracker status
    if [ -f "$TRACKER_PID_FILE" ]; then
        local tracker_pid=$(cat "$TRACKER_PID_FILE")
        if kill -0 $tracker_pid 2>/dev/null; then
            echo "  ✓ Tracker Server: Running (PID: $tracker_pid, Port: $TRACKER_PORT)"
        else
            echo "  ✗ Tracker Server: Not running"
        fi
    else
        echo "  ✗ Tracker Server: Not running"
    fi
    
    # Check web interface status
    if [ -f "$WEB_PID_FILE" ]; then
        local web_pid=$(cat "$WEB_PID_FILE")
        if kill -0 $web_pid 2>/dev/null; then
            echo "  ✓ Web Interface: Running (PID: $web_pid, Port: $WEB_PORT)"
        else
            echo "  ✗ Web Interface: Not running"
        fi
    else
        echo "  ✗ Web Interface: Not running"
    fi
    
    echo
}

# Main execution
case "$1" in
    "start")
        check_prerequisites
        create_directories
        start_tracker
        start_web_interface
        show_system_info
        setup_signal_handlers
        
        # Keep script running
        while true; do
            sleep 1
        done
        ;;
    "stop")
        stop_system
        ;;
    "status")
        show_status
        ;;
    "restart")
        stop_system
        sleep 2
        $0 start "$TRACKER_PORT" "$WEB_PORT" "$LOG_LEVEL"
        ;;
    "help"|"-h"|"--help")
        echo "P2P File Sharing System Run Script"
        echo
        echo "Usage: $0 [COMMAND] [TRACKER_PORT] [WEB_PORT] [LOG_LEVEL]"
        echo
        echo "COMMAND options:"
        echo "  start    - Start the system (default)"
        echo "  stop     - Stop the system"
        echo "  restart  - Restart the system"
        echo "  status   - Show system status"
        echo "  help     - Show this help message"
        echo
        echo "Parameters:"
        echo "  TRACKER_PORT - Port for tracker server (default: 8080)"
        echo "  WEB_PORT     - Port for web interface (default: 3000)"
        echo "  LOG_LEVEL    - Log level (default: info)"
        echo
        echo "Examples:"
        echo "  $0                    # Start with default ports"
        echo "  $0 start 9000 4000    # Start tracker on 9000, web on 4000"
        echo "  $0 stop               # Stop the system"
        echo "  $0 status             # Show system status"
        echo "  $0 restart            # Restart the system"
        echo
        exit 0
        ;;
    *)
        # Default to start command
        $0 start "$@"
        ;;
esac
