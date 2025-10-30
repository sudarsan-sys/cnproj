#ifndef DOWNLOAD_MANAGER_H
#define DOWNLOAD_MANAGER_H

#include "../../common/src/common.h"
#include "../../common/src/file_utils.h"
#include <string>
#include <vector>
#include <map>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>

class Client;

struct DownloadInfo {
    std::string filename;
    std::string group_id;
    std::string save_path;
    std::string sha1_hash;
    long file_size;
    int total_pieces;
    int downloaded_pieces;
    std::vector<bool> piece_status; // true if piece is downloaded
    std::vector<std::string> peers;
    std::atomic<bool> active;
    std::atomic<bool> completed;
    double progress;
    
    DownloadInfo() : file_size(0), total_pieces(0), downloaded_pieces(0), 
                     active(false), completed(false), progress(0.0) {}
};

class DownloadManager {
private:
    Client* client;
    std::map<std::string, DownloadInfo> downloads;
    std::mutex downloads_mutex;
    std::vector<std::thread> download_threads;
    std::atomic<bool> running;
    
    // Download operations
    bool start_download(DownloadInfo& download);
    void download_piece(const std::string& filename, int piece_index, const std::string& peer_ip, int peer_port);
    bool verify_piece(const std::string& piece_data, const std::string& expected_hash);
    void update_progress(DownloadInfo& download);
    void complete_download(DownloadInfo& download);
    
    // Peer management
    std::string select_best_peer(const std::vector<std::string>& peers);
    bool connect_to_peer(const std::string& peer_ip, int peer_port);
    
public:
    DownloadManager(Client* client);
    ~DownloadManager();
    
    // Download operations
    bool download_file(const std::string& filename, const std::string& group_id, const std::string& save_path);
    bool pause_download(const std::string& filename);
    bool resume_download(const std::string& filename);
    bool cancel_download(const std::string& filename);
    
    // Status and information
    std::vector<std::string> get_active_downloads();
    DownloadInfo get_download_info(const std::string& filename);
    double get_download_progress(const std::string& filename);
    bool is_download_active(const std::string& filename);
    bool is_download_completed(const std::string& filename);
    
    // Management
    void start();
    void stop();
    void cleanup_completed_downloads();
    
    // Statistics
    int get_active_download_count();
    long get_total_downloaded_bytes();
    void print_download_stats();
};

#endif
