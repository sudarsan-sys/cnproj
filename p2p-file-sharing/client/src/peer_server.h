#ifndef PEER_SERVER_H
#define PEER_SERVER_H

#include "../../common/src/common.h"
#include "../../common/src/network_utils.h"
#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <vector>

class Client;

class PeerServer {
private:
    int server_socket;
    int port;
    Client* client;
    std::atomic<bool> running;
    std::thread server_thread;
    std::mutex server_mutex;
    
    // Server operations
    bool start_server();
    void handle_peer_connection(int client_socket);
    void process_peer_message(int client_socket, const Message& msg);
    
    // Message handlers
    void handle_piece_request(int client_socket, const Message& msg);
    void handle_piece_data(int client_socket, const Message& msg);
    
    // File operations
    std::string get_piece_data(const std::string& filename, int piece_index);
    bool send_piece_data(int client_socket, const std::string& filename, int piece_index);
    
public:
    PeerServer(int port, Client* client);
    ~PeerServer();
    
    // Server lifecycle
    bool start();
    void stop();
    void run();
    
    // Status
    bool is_running() const;
    int get_port() const;
    
    // Statistics
    void print_server_stats();
};

#endif
