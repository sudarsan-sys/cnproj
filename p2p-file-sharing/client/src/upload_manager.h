#ifndef UPLOAD_MANAGER_H
#define UPLOAD_MANAGER_H

#include "../../common/src/common.h"
#include "../../common/src/file_utils.h"
#include <string>
#include <vector>
#include <map>
#include <thread>
#include <mutex>
#include <atomic>

class Client;

struct UploadInfo {
    std::string filename;
    std::string group_id;
    std::string filepath;
    std::string sha1_hash;
    long file_size;
    int total_pieces;
    std::vector<std::string> pieces;
    std::atomic<bool> active;
    std::atomic<bool> completed;
    double progress;
    
    UploadInfo() : file_size(0), total_pieces(0), active(false), completed(false), progress(0.0) {}
};

class UploadManager {
private:
    Client* client;
    std::map<std::string, UploadInfo> uploads;
    std::mutex uploads_mutex;
    std::atomic<bool> running;
    
    // Upload operations
    bool prepare_file_for_upload(const std::string& filepath, UploadInfo& upload_info);
    bool register_file_with_tracker(const UploadInfo& upload_info);
    void process_upload(UploadInfo& upload_info);
    
public:
    UploadManager(Client* client);
    ~UploadManager();
    
    // Upload operations
    bool upload_file(const std::string& filepath, const std::string& group_id);
    bool cancel_upload(const std::string& filename);
    
    // Status and information
    std::vector<std::string> get_active_uploads();
    UploadInfo get_upload_info(const std::string& filename);
    double get_upload_progress(const std::string& filename);
    bool is_upload_active(const std::string& filename);
    bool is_upload_completed(const std::string& filename);
    
    // Management
    void start();
    void stop();
    void cleanup_completed_uploads();
    
    // Statistics
    int get_active_upload_count();
    long get_total_uploaded_bytes();
    void print_upload_stats();
};

#endif
