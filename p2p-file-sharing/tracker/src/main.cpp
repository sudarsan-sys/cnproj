#include "tracker.h"
#include "user_manager.h"
#include "group_manager.h"
#include "file_tracker.h"
#include <iostream>
#include <signal.h>
#include <thread>

Tracker* tracker_instance = nullptr;

void signal_handler(int signal) {
    std::cout << "\nReceived signal " << signal << ". Shutting down gracefully..." << std::endl;
    if (tracker_instance) {
        tracker_instance->stop();
    }
    exit(0);
}

int main(int argc, char* argv[]) {
    int port = DEFAULT_TRACKER_PORT;
    
    // Parse command line arguments
    if (argc > 1) {
        try {
            port = std::stoi(argv[1]);
        } catch (const std::exception& e) {
            std::cerr << "Invalid port number: " << argv[1] << std::endl;
            std::cerr << "Usage: " << argv[0] << " [port]" << std::endl;
            return 1;
        }
    }
    
    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    std::cout << "Starting P2P Tracker Server on port " << port << std::endl;
    
    // Create and start tracker
    tracker_instance = new Tracker(port);
    
    if (!tracker_instance->start()) {
        std::cerr << "Failed to start tracker server" << std::endl;
        delete tracker_instance;
        return 1;
    }
    
    std::cout << "Tracker server started successfully!" << std::endl;
    std::cout << "Press Ctrl+C to stop the server" << std::endl;
    
    // Run the tracker
    tracker_instance->run();
    
    // Cleanup
    delete tracker_instance;
    return 0;
}
