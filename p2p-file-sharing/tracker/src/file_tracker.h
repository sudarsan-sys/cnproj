#ifndef FILE_TRACKER_H
#define FILE_TRACKER_H

#include "../../common/src/common.h"
#include <unordered_map>
#include <mutex>
#include <fstream>

class FileTracker {
private:
    std::unordered_map<std::string, FileInfo> files;
    std::mutex files_mutex;
    
    std::string files_file = "data/files.dat";
    
    // Helper functions
    bool file_exists(const std::string& filename, const std::string& group_id);
    void add_peer_to_file(const std::string& filename, const std::string& user_id);
    void remove_peer_from_file(const std::string& filename, const std::string& user_id);
    std::vector<std::string> get_peers_for_file(const std::string& filename);
    
public:
    FileTracker();
    ~FileTracker();
    
    // File operations
    Message upload_file(const Message& msg);
    Message download_file(const Message& msg);
    Message list_files(const Message& msg);
    Message get_peers_for_file(const Message& msg);
    
    // File management
    bool register_file(const std::string& filename, const std::string& group_id, 
                      const std::string& uploader, long file_size, 
                      const std::string& sha1_hash, int total_pieces);
    bool unregister_file(const std::string& filename, const std::string& group_id);
    FileInfo get_file_info(const std::string& filename, const std::string& group_id);
    std::vector<FileInfo> get_files_in_group(const std::string& group_id);
    std::vector<FileInfo> get_files_by_user(const std::string& user_id);
    
    // Peer management
    void add_peer(const std::string& filename, const std::string& user_id);
    void remove_peer(const std::string& filename, const std::string& user_id);
    std::vector<std::string> get_file_peers(const std::string& filename);
    
    // Data persistence
    void save_files();
    void load_files();
    
    // Statistics
    void print_stats();
    
    // Getters
    std::vector<FileInfo> get_all_files();
    int get_file_count();
    long get_total_file_size();
};

#endif
