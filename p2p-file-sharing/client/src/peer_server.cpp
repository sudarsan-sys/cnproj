#include "peer_server.h"
#include "client.h"
#include "../../common/src/protocol.h"
#include "../../common/src/file_utils.h"
#include <iostream>
#include <thread>

PeerServer::PeerServer(int port, Client* client) 
    : port(port), client(client), server_socket(-1), running(false) {
}

PeerServer::~PeerServer() {
    stop();
}

bool PeerServer::start() {
    std::lock_guard<std::mutex> lock(server_mutex);
    
    if (running) {
        return true; // Already running
    }
    
    if (!start_server()) {
        return false;
    }
    
    running = true;
    std::cout << "Peer server started on port " << port << std::endl;
    return true;
}

void PeerServer::stop() {
    std::lock_guard<std::mutex> lock(server_mutex);
    
    if (!running) {
        return;
    }
    
    running = false;
    
    if (server_socket >= 0) {
        close(server_socket);
        server_socket = -1;
    }
    
    if (server_thread.joinable()) {
        server_thread.join();
    }
    
    std::cout << "Peer server stopped" << std::endl;
}

void PeerServer::run() {
    while (running) {
        int client_socket = NetworkUtils::accept_connection(server_socket);
        if (client_socket < 0) {
            if (running) {
                std::cerr << "Error accepting peer connection" << std::endl;
            }
            continue;
        }
        
        // Handle peer connection in a separate thread
        std::thread peer_thread(&PeerServer::handle_peer_connection, this, client_socket);
        peer_thread.detach();
    }
}

bool PeerServer::start_server() {
    server_socket = NetworkUtils::create_socket();
    if (server_socket < 0) {
        std::cerr << "Failed to create peer server socket" << std::endl;
        return false;
    }
    
    if (!NetworkUtils::bind_socket(server_socket, port)) {
        std::cerr << "Failed to bind peer server socket to port " << port << std::endl;
        close(server_socket);
        server_socket = -1;
        return false;
    }
    
    if (!NetworkUtils::listen_socket(server_socket)) {
        std::cerr << "Failed to listen on peer server socket" << std::endl;
        close(server_socket);
        server_socket = -1;
        return false;
    }
    
    return true;
}

void PeerServer::handle_peer_connection(int client_socket) {
    try {
        while (running) {
            Message msg = receive_message(client_socket);
            if (msg.type == ERROR) {
                break;
            }
            
            process_peer_message(client_socket, msg);
        }
    } catch (const std::exception& e) {
        std::cerr << "Error handling peer connection: " << e.what() << std::endl;
    }
    
    close(client_socket);
}

void PeerServer::process_peer_message(int client_socket, const Message& msg) {
    switch (msg.type) {
        case PIECE_REQUEST:
            handle_piece_request(client_socket, msg);
            break;
        case PIECE_DATA:
            handle_piece_data(client_socket, msg);
            break;
        default:
            std::cerr << "Unknown message type from peer: " << static_cast<int>(msg.type) << std::endl;
            break;
    }
}

void PeerServer::handle_piece_request(int client_socket, const Message& msg) {
    std::vector<std::string> parts = split_string(msg.data, ':');
    if (parts.size() != 2) {
        std::cerr << "Invalid piece request format" << std::endl;
        return;
    }
    
    std::string filename = parts[0];
    int piece_index = std::stoi(parts[1]);
    
    std::cout << "Received piece request for " << filename << " piece " << piece_index << std::endl;
    
    // Send piece data
    if (!send_piece_data(client_socket, filename, piece_index)) {
        std::cerr << "Failed to send piece data for " << filename << " piece " << piece_index << std::endl;
    }
}

void PeerServer::handle_piece_data(int client_socket, const Message& msg) {
    // This would be used if we implement piece data forwarding
    // For now, we just log the received piece data
    std::cout << "Received piece data: " << msg.data << std::endl;
}

std::string PeerServer::get_piece_data(const std::string& filename, int piece_index) {
    // Get piece data from piece manager
    PieceManager* piece_manager = client->get_piece_manager();
    if (piece_manager && piece_manager->has_piece(filename, piece_index)) {
        return piece_manager->get_piece(filename, piece_index);
    }
    
    // Try to read from local file
    std::string filepath = "data/shared_files/" + filename;
    if (FileUtils::file_exists(filepath)) {
        return FileUtils::read_piece_from_file(filepath, piece_index);
    }
    
    return "";
}

bool PeerServer::send_piece_data(int client_socket, const std::string& filename, int piece_index) {
    std::string piece_data = get_piece_data(filename, piece_index);
    if (piece_data.empty()) {
        std::cerr << "No piece data available for " << filename << " piece " << piece_index << std::endl;
        return false;
    }
    
    // Calculate piece hash
    std::string piece_hash = FileUtils::calculate_piece_hash(piece_data);
    
    // Create piece data message
    Message piece_msg;
    piece_msg.type = PIECE_DATA;
    piece_msg.user_id = client->get_user_id();
    piece_msg.data = Protocol::piece_data_message(filename, piece_index, piece_data, piece_hash);
    
    // Send message header
    if (!send_message(client_socket, piece_msg)) {
        std::cerr << "Failed to send piece message header" << std::endl;
        return false;
    }
    
    // Send piece data
    if (!NetworkUtils::send_data(client_socket, piece_data)) {
        std::cerr << "Failed to send piece data" << std::endl;
        return false;
    }
    
    std::cout << "Sent piece " << piece_index << " of " << filename 
              << " (" << piece_data.length() << " bytes)" << std::endl;
    return true;
}

bool PeerServer::is_running() const {
    return running;
}

int PeerServer::get_port() const {
    return port;
}

void PeerServer::print_server_stats() {
    std::cout << "\n=== Peer Server Statistics ===" << std::endl;
    std::cout << "Port: " << port << std::endl;
    std::cout << "Running: " << (running ? "Yes" : "No") << std::endl;
    std::cout << "=============================" << std::endl;
}
