#include "network_utils.h"
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>

// Socket operations
int NetworkUtils::create_socket() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        std::cerr << "Error creating socket" << std::endl;
        return -1;
    }
    
    // Set socket options
    int opt = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::cerr << "Error setting socket options" << std::endl;
        close(sock);
        return -1;
    }
    
    return sock;
}

bool NetworkUtils::bind_socket(int socket, int port) {
    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);
    
    if (bind(socket, (struct sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Error binding socket to port " << port << std::endl;
        return false;
    }
    
    return true;
}

bool NetworkUtils::listen_socket(int socket, int backlog) {
    if (listen(socket, backlog) < 0) {
        std::cerr << "Error listening on socket" << std::endl;
        return false;
    }
    
    return true;
}

int NetworkUtils::accept_connection(int socket) {
    struct sockaddr_in client_address;
    socklen_t client_len = sizeof(client_address);
    
    int client_socket = accept(socket, (struct sockaddr*)&client_address, &client_len);
    if (client_socket < 0) {
        std::cerr << "Error accepting connection" << std::endl;
        return -1;
    }
    
    return client_socket;
}

bool NetworkUtils::connect_to_server(int socket, const std::string& host, int port) {
    struct sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(port);
    
    if (inet_pton(AF_INET, host.c_str(), &server_address.sin_addr) <= 0) {
        std::cerr << "Invalid address: " << host << std::endl;
        return false;
    }
    
    if (connect(socket, (struct sockaddr*)&server_address, sizeof(server_address)) < 0) {
        std::cerr << "Error connecting to " << host << ":" << port << std::endl;
        return false;
    }
    
    return true;
}

// Data transmission
bool NetworkUtils::send_data(int socket, const std::string& data) {
    size_t length = data.length();
    
    // Send data length first
    if (send(socket, &length, sizeof(length), 0) < 0) {
        return false;
    }
    
    // Send data
    if (send(socket, data.c_str(), length, 0) < 0) {
        return false;
    }
    
    return true;
}

std::string NetworkUtils::receive_data(int socket) {
    size_t length;
    
    // Receive data length
    if (recv(socket, &length, sizeof(length), 0) <= 0) {
        return "";
    }
    
    // Receive data
    std::vector<char> buffer(length + 1);
    if (recv(socket, buffer.data(), length, 0) <= 0) {
        return "";
    }
    
    buffer[length] = '\0';
    return std::string(buffer.data());
}

bool NetworkUtils::send_file(int socket, const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    // Get file size
    file.seekg(0, std::ios::end);
    size_t file_size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    // Send file size
    if (send(socket, &file_size, sizeof(file_size), 0) < 0) {
        return false;
    }
    
    // Send file data
    char buffer[BUFFER_SIZE];
    while (file.read(buffer, BUFFER_SIZE) || file.gcount() > 0) {
        if (send(socket, buffer, file.gcount(), 0) < 0) {
            return false;
        }
    }
    
    return true;
}

bool NetworkUtils::receive_file(int socket, const std::string& filepath) {
    std::ofstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    // Receive file size
    size_t file_size;
    if (recv(socket, &file_size, sizeof(file_size), 0) <= 0) {
        return false;
    }
    
    // Receive file data
    char buffer[BUFFER_SIZE];
    size_t remaining = file_size;
    
    while (remaining > 0) {
        size_t to_read = std::min(remaining, (size_t)BUFFER_SIZE);
        ssize_t received = recv(socket, buffer, to_read, 0);
        
        if (received <= 0) {
            return false;
        }
        
        file.write(buffer, received);
        remaining -= received;
    }
    
    return true;
}

// Socket configuration
bool NetworkUtils::set_socket_non_blocking(int socket) {
    int flags = fcntl(socket, F_GETFL, 0);
    if (flags < 0) {
        return false;
    }
    
    return fcntl(socket, F_SETFL, flags | O_NONBLOCK) >= 0;
}

bool NetworkUtils::set_socket_timeout(int socket, int timeout_seconds) {
    struct timeval timeout;
    timeout.tv_sec = timeout_seconds;
    timeout.tv_usec = 0;
    
    if (setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        return false;
    }
    
    if (setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout)) < 0) {
        return false;
    }
    
    return true;
}

// Network utilities
std::string NetworkUtils::get_local_ip() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        return "127.0.0.1";
    }
    
    // Connect to a dummy address to get local IP
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(80);
    inet_pton(AF_INET, "8.8.8.8", &addr.sin_addr);
    
    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(sock);
        return "127.0.0.1";
    }
    
    struct sockaddr_in local_addr;
    socklen_t len = sizeof(local_addr);
    getsockname(sock, (struct sockaddr*)&local_addr, &len);
    
    char ip_str[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &local_addr.sin_addr, ip_str, INET_ADDRSTRLEN);
    
    close(sock);
    return std::string(ip_str);
}

bool NetworkUtils::is_port_available(int port) {
    int sock = create_socket();
    if (sock < 0) {
        return false;
    }
    
    bool available = bind_socket(sock, port);
    close(sock);
    
    return available;
}

int NetworkUtils::find_available_port(int start_port, int max_port) {
    for (int port = start_port; port <= max_port; ++port) {
        if (is_port_available(port)) {
            return port;
        }
    }
    
    return -1;
}
