#include "client.h"
#include "download_manager.h"
#include "upload_manager.h"
#include "piece_manager.h"
#include "peer_server.h"
#include <iostream>
#include <signal.h>
#include <thread>

Client* client_instance = nullptr;

void signal_handler(int signal) {
    std::cout << "\nReceived signal " << signal << ". Shutting down gracefully..." << std::endl;
    if (client_instance) {
        client_instance->stop();
    }
    exit(0);
}

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [options]" << std::endl;
    std::cout << "Options:" << std::endl;
    std::cout << "  -t <host:port>  Tracker server address (default: localhost:8080)" << std::endl;
    std::cout << "  -p <port>       Local peer server port (default: 9090)" << std::endl;
    std::cout << "  -u <user_id>    User ID for authentication" << std::endl;
    std::cout << "  -w <password>   Password for authentication" << std::endl;
    std::cout << "  -h              Show this help message" << std::endl;
}

int main(int argc, char* argv[]) {
    std::string tracker_host = "localhost";
    int tracker_port = DEFAULT_TRACKER_PORT;
    int peer_port = DEFAULT_PEER_PORT;
    std::string user_id;
    std::string password;
    
    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-t" && i + 1 < argc) {
            std::string tracker_addr = argv[++i];
            size_t colon_pos = tracker_addr.find(':');
            if (colon_pos != std::string::npos) {
                tracker_host = tracker_addr.substr(0, colon_pos);
                tracker_port = std::stoi(tracker_addr.substr(colon_pos + 1));
            } else {
                tracker_host = tracker_addr;
            }
        } else if (arg == "-p" && i + 1 < argc) {
            peer_port = std::stoi(argv[++i]);
        } else if (arg == "-u" && i + 1 < argc) {
            user_id = argv[++i];
        } else if (arg == "-w" && i + 1 < argc) {
            password = argv[++i];
        } else if (arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown option: " << arg << std::endl;
            print_usage(argv[0]);
            return 1;
        }
    }
    
    if (user_id.empty() || password.empty()) {
        std::cerr << "User ID and password are required" << std::endl;
        print_usage(argv[0]);
        return 1;
    }
    
    // Set up signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    std::cout << "Starting P2P Client..." << std::endl;
    std::cout << "Tracker: " << tracker_host << ":" << tracker_port << std::endl;
    std::cout << "Peer Port: " << peer_port << std::endl;
    std::cout << "User: " << user_id << std::endl;
    
    // Create and start client
    client_instance = new Client(tracker_host, tracker_port, peer_port, user_id, password);
    
    if (!client_instance->start()) {
        std::cerr << "Failed to start client" << std::endl;
        delete client_instance;
        return 1;
    }
    
    std::cout << "Client started successfully!" << std::endl;
    std::cout << "Press Ctrl+C to stop the client" << std::endl;
    
    // Run the client
    client_instance->run();
    
    // Cleanup
    delete client_instance;
    return 0;
}
