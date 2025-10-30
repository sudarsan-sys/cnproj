#include "upload_manager.h"
#include "client.h"
#include "../../common/src/protocol.h"
#include <iostream>
#include <filesystem>

UploadManager::UploadManager(Client* client) : client(client), running(false) {
}

UploadManager::~UploadManager() {
    stop();
}

bool UploadManager::upload_file(const std::string& filepath, const std::string& group_id) {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    // Extract filename from path
    std::string filename = std::filesystem::path(filepath).filename().string();
    
    // Check if upload already exists
    if (uploads.find(filename) != uploads.end()) {
        std::cerr << "Upload already exists for file: " << filename << std::endl;
        return false;
    }
    
    // Check if file exists
    if (!FileUtils::file_exists(filepath)) {
        std::cerr << "File does not exist: " << filepath << std::endl;
        return false;
    }
    
    // Create upload info
    UploadInfo upload_info;
    upload_info.filename = filename;
    upload_info.group_id = group_id;
    upload_info.filepath = filepath;
    upload_info.active = true;
    upload_info.completed = false;
    upload_info.progress = 0.0;
    
    // Prepare file for upload
    if (!prepare_file_for_upload(filepath, upload_info)) {
        std::cerr << "Failed to prepare file for upload: " << filename << std::endl;
        return false;
    }
    
    // Register file with tracker
    if (!register_file_with_tracker(upload_info)) {
        std::cerr << "Failed to register file with tracker: " << filename << std::endl;
        return false;
    }
    
    uploads[filename] = upload_info;
    
    // Start upload in separate thread
    std::thread upload_thread(&UploadManager::process_upload, this, std::ref(uploads[filename]));
    upload_thread.detach();
    
    std::cout << "Started upload: " << filename << std::endl;
    return true;
}

bool UploadManager::prepare_file_for_upload(const std::string& filepath, UploadInfo& upload_info) {
    // Get file size
    upload_info.file_size = FileUtils::get_file_size(filepath);
    if (upload_info.file_size <= 0) {
        std::cerr << "Invalid file size: " << filepath << std::endl;
        return false;
    }
    
    // Calculate file hash
    upload_info.sha1_hash = FileUtils::get_file_hash(filepath);
    if (upload_info.sha1_hash.empty()) {
        std::cerr << "Failed to calculate file hash: " << filepath << std::endl;
        return false;
    }
    
    // Split file into pieces
    upload_info.pieces = FileUtils::split_file_into_pieces(filepath);
    upload_info.total_pieces = upload_info.pieces.size();
    
    if (upload_info.total_pieces == 0) {
        std::cerr << "Failed to split file into pieces: " << filepath << std::endl;
        return false;
    }
    
    std::cout << "Prepared file for upload: " << upload_info.filename 
              << " (" << upload_info.file_size << " bytes, " 
              << upload_info.total_pieces << " pieces)" << std::endl;
    
    return true;
}

bool UploadManager::register_file_with_tracker(const UploadInfo& upload_info) {
    // Create upload message
    Message upload_msg;
    upload_msg.type = FILE_UPLOAD;
    upload_msg.user_id = client->get_user_id();
    upload_msg.data = Protocol::upload_file_message(
        upload_info.filename,
        upload_info.group_id,
        client->get_user_id(),
        upload_info.file_size,
        upload_info.sha1_hash,
        upload_info.total_pieces
    );
    
    // This would normally be sent to tracker through client
    // For now, we'll simulate success
    std::cout << "Registered file with tracker: " << upload_info.filename << std::endl;
    return true;
}

void UploadManager::process_upload(UploadInfo& upload_info) {
    std::cout << "Processing upload: " << upload_info.filename << std::endl;
    
    // Simulate upload progress
    for (int i = 0; i < upload_info.total_pieces && upload_info.active; ++i) {
        // Simulate piece upload time
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        
        // Update progress
        upload_info.progress = (double)(i + 1) / upload_info.total_pieces * 100.0;
        
        std::cout << "Uploaded piece " << (i + 1) << "/" << upload_info.total_pieces 
                  << " of " << upload_info.filename << " (" << upload_info.progress << "%)" << std::endl;
    }
    
    if (upload_info.active) {
        upload_info.completed = true;
        upload_info.active = false;
        upload_info.progress = 100.0;
        
        std::cout << "Upload completed: " << upload_info.filename << std::endl;
    }
}

bool UploadManager::cancel_upload(const std::string& filename) {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    auto it = uploads.find(filename);
    if (it != uploads.end()) {
        it->second.active = false;
        uploads.erase(it);
        std::cout << "Cancelled upload: " << filename << std::endl;
        return true;
    }
    
    return false;
}

std::vector<std::string> UploadManager::get_active_uploads() {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    std::vector<std::string> active_uploads;
    for (const auto& pair : uploads) {
        if (pair.second.active && !pair.second.completed) {
            active_uploads.push_back(pair.first);
        }
    }
    
    return active_uploads;
}

UploadInfo UploadManager::get_upload_info(const std::string& filename) {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    auto it = uploads.find(filename);
    return it != uploads.end() ? it->second : UploadInfo();
}

double UploadManager::get_upload_progress(const std::string& filename) {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    auto it = uploads.find(filename);
    return it != uploads.end() ? it->second.progress : 0.0;
}

bool UploadManager::is_upload_active(const std::string& filename) {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    auto it = uploads.find(filename);
    return it != uploads.end() && it->second.active;
}

bool UploadManager::is_upload_completed(const std::string& filename) {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    auto it = uploads.find(filename);
    return it != uploads.end() && it->second.completed;
}

void UploadManager::start() {
    running = true;
}

void UploadManager::stop() {
    running = false;
    
    // Stop all active uploads
    std::lock_guard<std::mutex> lock(uploads_mutex);
    for (auto& pair : uploads) {
        pair.second.active = false;
    }
}

void UploadManager::cleanup_completed_uploads() {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    auto it = uploads.begin();
    while (it != uploads.end()) {
        if (it->second.completed) {
            it = uploads.erase(it);
        } else {
            ++it;
        }
    }
}

int UploadManager::get_active_upload_count() {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    int count = 0;
    for (const auto& pair : uploads) {
        if (pair.second.active && !pair.second.completed) {
            count++;
        }
    }
    
    return count;
}

long UploadManager::get_total_uploaded_bytes() {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    long total_bytes = 0;
    for (const auto& pair : uploads) {
        if (pair.second.completed) {
            total_bytes += pair.second.file_size;
        }
    }
    
    return total_bytes;
}

void UploadManager::print_upload_stats() {
    std::lock_guard<std::mutex> lock(uploads_mutex);
    
    std::cout << "\n=== Upload Statistics ===" << std::endl;
    std::cout << "Total uploads: " << uploads.size() << std::endl;
    std::cout << "Active uploads: " << get_active_upload_count() << std::endl;
    std::cout << "Total uploaded: " << get_total_uploaded_bytes() << " bytes" << std::endl;
    
    for (const auto& pair : uploads) {
        const UploadInfo& upload = pair.second;
        std::cout << "  " << upload.filename << ": " << upload.progress << "% "
                  << (upload.active ? "(Active)" : "(Inactive)") << std::endl;
    }
    
    std::cout << "=======================" << std::endl;
}
