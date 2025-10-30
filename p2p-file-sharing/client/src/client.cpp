#include "client.h"
#include "../../common/src/protocol.h"
#include <iostream>
#include <thread>
#include <chrono>

Client::Client(const std::string& tracker_host, int tracker_port, int peer_port, 
               const std::string& user_id, const std::string& password)
    : tracker_host(tracker_host), tracker_port(tracker_port), peer_port(peer_port),
      user_id(user_id), password(password), tracker_socket(-1), running(false), connected_to_tracker(false) {
    
    // Initialize component managers
    download_manager = new DownloadManager(this);
    upload_manager = new UploadManager(this);
    piece_manager = new PieceManager();
    peer_server = new PeerServer(peer_port, this);
}

Client::~Client() {
    stop();
    
    delete download_manager;
    delete upload_manager;
    delete piece_manager;
    delete peer_server;
}

bool Client::start() {
    running = true;
    
    // Start peer server
    if (!peer_server->start()) {
        std::cerr << "Failed to start peer server" << std::endl;
        return false;
    }
    
    // Connect to tracker
    if (!connect_to_tracker()) {
        std::cerr << "Failed to connect to tracker" << std::endl;
        return false;
    }
    
    // Authenticate with tracker
    if (!authenticate()) {
        std::cerr << "Failed to authenticate with tracker" << std::endl;
        disconnect_from_tracker();
        return false;
    }
    
    // Start tracker message handling thread
    tracker_thread = std::thread(&Client::handle_tracker_messages, this);
    
    // Start peer server thread
    peer_server_thread = std::thread(&PeerServer::run, peer_server);
    
    connected_to_tracker = true;
    std::cout << "Client started successfully" << std::endl;
    return true;
}

void Client::stop() {
    running = false;
    
    // Logout from tracker
    if (connected_to_tracker) {
        logout();
    }
    
    // Disconnect from tracker
    disconnect_from_tracker();
    
    // Stop peer server
    if (peer_server) {
        peer_server->stop();
    }
    
    // Wait for threads to finish
    if (tracker_thread.joinable()) {
        tracker_thread.join();
    }
    
    if (peer_server_thread.joinable()) {
        peer_server_thread.join();
    }
    
    std::cout << "Client stopped" << std::endl;
}

void Client::run() {
    while (running) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // Check connection status
        if (!connected_to_tracker) {
            std::cout << "Attempting to reconnect to tracker..." << std::endl;
            if (connect_to_tracker() && authenticate()) {
                connected_to_tracker = true;
                std::cout << "Reconnected to tracker" << std::endl;
            } else {
                std::this_thread::sleep_for(std::chrono::seconds(5));
            }
        }
    }
}

bool Client::connect_to_tracker() {
    std::lock_guard<std::mutex> lock(tracker_mutex);
    
    tracker_socket = NetworkUtils::create_socket();
    if (tracker_socket < 0) {
        return false;
    }
    
    if (!NetworkUtils::connect_to_server(tracker_socket, tracker_host, tracker_port)) {
        close(tracker_socket);
        tracker_socket = -1;
        return false;
    }
    
    return true;
}

void Client::disconnect_from_tracker() {
    std::lock_guard<std::mutex> lock(tracker_mutex);
    
    if (tracker_socket >= 0) {
        close(tracker_socket);
        tracker_socket = -1;
    }
    
    connected_to_tracker = false;
}

void Client::handle_tracker_messages() {
    while (running && connected_to_tracker) {
        try {
            Message msg = receive_message(tracker_socket);
            if (msg.type == ERROR) {
                std::cerr << "Lost connection to tracker" << std::endl;
                connected_to_tracker = false;
                break;
            }
            
            process_tracker_response(msg);
        } catch (const std::exception& e) {
            std::cerr << "Error handling tracker message: " << e.what() << std::endl;
            connected_to_tracker = false;
            break;
        }
    }
}

Message Client::send_message_to_tracker(const Message& msg) {
    std::lock_guard<std::mutex> lock(tracker_mutex);
    
    if (tracker_socket < 0 || !send_message(tracker_socket, msg)) {
        Message error_msg;
        error_msg.type = ERROR;
        error_msg.data = "Not connected to tracker";
        return error_msg;
    }
    
    return receive_message(tracker_socket);
}

void Client::process_tracker_response(const Message& msg) {
    // Handle different types of tracker responses
    switch (msg.type) {
        case SUCCESS:
            std::cout << "Tracker response: " << msg.data << std::endl;
            break;
        case ERROR:
            std::cerr << "Tracker error: " << msg.data << std::endl;
            break;
        default:
            std::cout << "Received message from tracker: " << msg.data << std::endl;
            break;
    }
}

bool Client::authenticate() {
    // Try to login first
    Message login_msg;
    login_msg.type = USER_LOGIN;
    login_msg.user_id = user_id;
    login_msg.data = Protocol::login_message(user_id, password);
    
    Message response = send_message_to_tracker(login_msg);
    
    if (response.type == SUCCESS) {
        session_id = response.data;
        std::cout << "Successfully logged in as " << user_id << std::endl;
        return true;
    }
    
    // If login fails, try to create user
    std::cout << "Login failed, attempting to create user..." << std::endl;
    
    Message create_msg;
    create_msg.type = USER_CREATE;
    create_msg.user_id = user_id;
    create_msg.data = Protocol::create_user_message(user_id, password);
    
    response = send_message_to_tracker(create_msg);
    
    if (response.type == SUCCESS) {
        // Try login again
        response = send_message_to_tracker(login_msg);
        if (response.type == SUCCESS) {
            session_id = response.data;
            std::cout << "User created and logged in as " << user_id << std::endl;
            return true;
        }
    }
    
    std::cerr << "Authentication failed: " << response.data << std::endl;
    return false;
}

void Client::logout() {
    if (!session_id.empty()) {
        Message logout_msg;
        logout_msg.type = USER_LOGOUT;
        logout_msg.user_id = user_id;
        logout_msg.data = session_id;
        
        send_message_to_tracker(logout_msg);
        session_id.clear();
    }
}

bool Client::upload_file(const std::string& filepath, const std::string& group_id) {
    return upload_manager->upload_file(filepath, group_id);
}

bool Client::download_file(const std::string& filename, const std::string& group_id, const std::string& save_path) {
    return download_manager->download_file(filename, group_id, save_path);
}

std::vector<std::string> Client::list_files(const std::string& group_id) {
    Message list_msg;
    list_msg.type = FILE_LIST;
    list_msg.user_id = user_id;
    list_msg.data = group_id;
    
    Message response = send_message_to_tracker(list_msg);
    
    if (response.type == SUCCESS) {
        return Protocol::parse_file_list(response.data);
    }
    
    return std::vector<std::string>();
}

std::vector<std::string> Client::list_groups() {
    Message list_msg;
    list_msg.type = GROUP_LIST;
    list_msg.user_id = user_id;
    list_msg.data = "";
    
    Message response = send_message_to_tracker(list_msg);
    
    if (response.type == SUCCESS) {
        return Protocol::parse_group_list(response.data);
    }
    
    return std::vector<std::string>();
}

bool Client::create_group(const std::string& group_id) {
    Message create_msg;
    create_msg.type = GROUP_CREATE;
    create_msg.user_id = user_id;
    create_msg.data = Protocol::create_group_message(group_id, user_id);
    
    Message response = send_message_to_tracker(create_msg);
    return response.type == SUCCESS;
}

bool Client::join_group(const std::string& group_id) {
    Message join_msg;
    join_msg.type = GROUP_JOIN;
    join_msg.user_id = user_id;
    join_msg.data = Protocol::join_group_message(group_id, user_id);
    
    Message response = send_message_to_tracker(join_msg);
    return response.type == SUCCESS;
}

bool Client::leave_group(const std::string& group_id) {
    Message leave_msg;
    leave_msg.type = GROUP_LEAVE;
    leave_msg.user_id = user_id;
    leave_msg.data = Protocol::join_group_message(group_id, user_id);
    
    Message response = send_message_to_tracker(leave_msg);
    return response.type == SUCCESS;
}

bool Client::is_connected() const {
    return connected_to_tracker;
}

std::string Client::get_user_id() const {
    return user_id;
}

std::string Client::get_session_id() const {
    return session_id;
}

void Client::print_status() {
    std::cout << "\n=== Client Status ===" << std::endl;
    std::cout << "User ID: " << user_id << std::endl;
    std::cout << "Connected to tracker: " << (connected_to_tracker ? "Yes" : "No") << std::endl;
    std::cout << "Peer server port: " << peer_port << std::endl;
    std::cout << "Session ID: " << session_id << std::endl;
    std::cout << "===================" << std::endl;
}

DownloadManager* Client::get_download_manager() const {
    return download_manager;
}

UploadManager* Client::get_upload_manager() const {
    return upload_manager;
}

PieceManager* Client::get_piece_manager() const {
    return piece_manager;
}

PeerServer* Client::get_peer_server() const {
    return peer_server;
}
