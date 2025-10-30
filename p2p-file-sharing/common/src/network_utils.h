#ifndef NETWORK_UTILS_H
#define NETWORK_UTILS_H

#include "common.h"

class NetworkUtils {
public:
    // Socket operations
    static int create_socket();
    static bool bind_socket(int socket, int port);
    static bool listen_socket(int socket, int backlog = MAX_CONNECTIONS);
    static int accept_connection(int socket);
    static bool connect_to_server(int socket, const std::string& host, int port);
    
    // Data transmission
    static bool send_data(int socket, const std::string& data);
    static std::string receive_data(int socket);
    static bool send_file(int socket, const std::string& filepath);
    static bool receive_file(int socket, const std::string& filepath);
    
    // Socket configuration
    static bool set_socket_non_blocking(int socket);
    static bool set_socket_timeout(int socket, int timeout_seconds);
    
    // Network utilities
    static std::string get_local_ip();
    static bool is_port_available(int port);
    static int find_available_port(int start_port, int max_port);
};

#endif
