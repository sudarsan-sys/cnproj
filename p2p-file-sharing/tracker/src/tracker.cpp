#include "tracker.h"
#include "user_manager.h"
#include "group_manager.h"
#include "file_tracker.h"
#include <iostream>
#include <thread>
#include <algorithm>

Tracker::Tracker(int port) : port(port), running(false) {
    // Initialize managers
    user_manager = new UserManager();
    group_manager = new GroupManager();
    file_tracker = new FileTracker();
    
    // Load existing data
    load_data();
}

Tracker::~Tracker() {
    stop();
    save_data();
    
    delete user_manager;
    delete group_manager;
    delete file_tracker;
}

bool Tracker::start() {
    server_socket = NetworkUtils::create_socket();
    if (server_socket < 0) {
        return false;
    }
    
    if (!NetworkUtils::bind_socket(server_socket, port)) {
        close(server_socket);
        return false;
    }
    
    if (!NetworkUtils::listen_socket(server_socket)) {
        close(server_socket);
        return false;
    }
    
    running = true;
    std::cout << "Tracker server listening on port " << port << std::endl;
    return true;
}

void Tracker::stop() {
    running = false;
    if (server_socket >= 0) {
        close(server_socket);
        server_socket = -1;
    }
}

void Tracker::run() {
    while (running) {
        int client_socket = NetworkUtils::accept_connection(server_socket);
        if (client_socket < 0) {
            if (running) {
                std::cerr << "Error accepting connection" << std::endl;
            }
            continue;
        }
        
        // Handle client in a separate thread
        std::thread client_thread(&Tracker::handle_client, this, client_socket);
        client_thread.detach();
    }
}

void Tracker::handle_client(int client_socket) {
    try {
        while (running) {
            Message msg = receive_message(client_socket);
            if (msg.type == ERROR) {
                break;
            }
            
            Message response = process_message(msg);
            if (!send_message(client_socket, response)) {
                break;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error handling client: " << e.what() << std::endl;
    }
    
    cleanup_client(client_socket);
}

Message Tracker::process_message(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    try {
        switch (msg.type) {
            case USER_CREATE:
                response = user_manager->create_user(msg);
                break;
            case USER_LOGIN:
                response = user_manager->login_user(msg);
                break;
            case USER_LOGOUT:
                response = user_manager->logout_user(msg);
                break;
            case GROUP_CREATE:
                response = group_manager->create_group(msg);
                break;
            case GROUP_JOIN:
                response = group_manager->join_group(msg);
                break;
            case GROUP_LEAVE:
                response = group_manager->leave_group(msg);
                break;
            case GROUP_LIST:
                response = group_manager->list_groups(msg);
                break;
            case FILE_UPLOAD:
                response = file_tracker->upload_file(msg);
                break;
            case FILE_DOWNLOAD:
                response = file_tracker->download_file(msg);
                break;
            case FILE_LIST:
                response = file_tracker->list_files(msg);
                break;
            case PEER_REQUEST:
                response = file_tracker->get_peers_for_file(msg);
                break;
            default:
                response.type = ERROR;
                response.data = "Unknown message type";
                break;
        }
    } catch (const std::exception& e) {
        response.type = ERROR;
        response.data = "Server error: " + std::string(e.what());
    }
    
    return response;
}

void Tracker::cleanup_client(int client_socket) {
    close(client_socket);
}

void Tracker::save_data() {
    std::cout << "Saving tracker data..." << std::endl;
    
    // Save user data
    user_manager->save_users();
    
    // Save group data
    group_manager->save_groups();
    
    // Save file data
    file_tracker->save_files();
    
    std::cout << "Tracker data saved successfully" << std::endl;
}

void Tracker::load_data() {
    std::cout << "Loading tracker data..." << std::endl;
    
    // Load user data
    user_manager->load_users();
    
    // Load group data
    group_manager->load_groups();
    
    // Load file data
    file_tracker->load_files();
    
    std::cout << "Tracker data loaded successfully" << std::endl;
}

void Tracker::print_stats() {
    std::cout << "\n=== Tracker Statistics ===" << std::endl;
    std::cout << "Port: " << port << std::endl;
    std::cout << "Running: " << (running ? "Yes" : "No") << std::endl;
    
    user_manager->print_stats();
    group_manager->print_stats();
    file_tracker->print_stats();
    
    std::cout << "=========================" << std::endl;
}
