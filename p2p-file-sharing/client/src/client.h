#ifndef CLIENT_H
#define CLIENT_H

#include "../../common/src/common.h"
#include "../../common/src/network_utils.h"
#include "download_manager.h"
#include "upload_manager.h"
#include "piece_manager.h"
#include "peer_server.h"
#include <string>
#include <thread>
#include <mutex>
#include <atomic>

class Client {
private:
    std::string tracker_host;
    int tracker_port;
    int peer_port;
    std::string user_id;
    std::string password;
    std::string session_id;
    
    int tracker_socket;
    std::atomic<bool> running;
    std::atomic<bool> connected_to_tracker;
    
    // Component managers
    DownloadManager* download_manager;
    UploadManager* upload_manager;
    PieceManager* piece_manager;
    PeerServer* peer_server;
    
    // Threads
    std::thread tracker_thread;
    std::thread peer_server_thread;
    
    // Mutexes
    std::mutex tracker_mutex;
    
    // Connection management
    bool connect_to_tracker();
    void disconnect_from_tracker();
    void handle_tracker_messages();
    
    // Message handling
    Message send_message_to_tracker(const Message& msg);
    void process_tracker_response(const Message& msg);
    
    // Authentication
    bool authenticate();
    void logout();
    
public:
    Client(const std::string& tracker_host, int tracker_port, int peer_port, 
           const std::string& user_id, const std::string& password);
    ~Client();
    
    // Client lifecycle
    bool start();
    void stop();
    void run();
    
    // File operations
    bool upload_file(const std::string& filepath, const std::string& group_id);
    bool download_file(const std::string& filename, const std::string& group_id, const std::string& save_path);
    std::vector<std::string> list_files(const std::string& group_id = "");
    std::vector<std::string> list_groups();
    
    // Group operations
    bool create_group(const std::string& group_id);
    bool join_group(const std::string& group_id);
    bool leave_group(const std::string& group_id);
    
    // Status and statistics
    bool is_connected() const;
    std::string get_user_id() const;
    std::string get_session_id() const;
    void print_status();
    
    // Getters for components
    DownloadManager* get_download_manager() const;
    UploadManager* get_upload_manager() const;
    PieceManager* get_piece_manager() const;
    PeerServer* get_peer_server() const;
};

#endif
