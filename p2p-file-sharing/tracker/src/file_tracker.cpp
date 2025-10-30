#include "file_tracker.h"
#include "../../common/src/protocol.h"
#include <iostream>
#include <fstream>
#include <algorithm>

FileTracker::FileTracker() {
    load_files();
}

FileTracker::~FileTracker() {
    save_files();
}

Message FileTracker::upload_file(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::vector<std::string> parts = split_string(msg.data, ':');
    if (parts.size() != 6) {
        response.type = ERROR;
        response.data = "Invalid message format";
        return response;
    }
    
    std::string filename = parts[0];
    std::string group_id = parts[1];
    std::string uploader = parts[2];
    long file_size = std::stol(parts[3]);
    std::string sha1_hash = parts[4];
    int total_pieces = std::stoi(parts[5]);
    
    // Validate input
    if (!Protocol::validate_filename(filename)) {
        response.type = ERROR;
        response.data = "Invalid filename";
        return response;
    }
    
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::string file_key = filename + ":" + group_id;
    
    if (file_exists(filename, group_id)) {
        // File already exists, just add this peer
        add_peer_to_file(filename, uploader);
        response.type = SUCCESS;
        response.data = "File already exists, peer added";
    } else {
        // Register new file
        FileInfo file_info;
        file_info.filename = filename;
        file_info.group_id = group_id;
        file_info.uploader = uploader;
        file_info.file_size = file_size;
        file_info.sha1_hash = sha1_hash;
        file_info.total_pieces = total_pieces;
        file_info.peers_with_file.push_back(uploader);
        
        files[file_key] = file_info;
        
        response.type = SUCCESS;
        response.data = "File registered successfully";
    }
    
    std::cout << "File uploaded: " << filename << " by " << uploader << " in group " << group_id << std::endl;
    return response;
}

Message FileTracker::download_file(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::vector<std::string> parts = split_string(msg.data, ':');
    if (parts.size() != 2) {
        response.type = ERROR;
        response.data = "Invalid message format";
        return response;
    }
    
    std::string filename = parts[0];
    std::string group_id = parts[1];
    
    std::lock_guard<std::mutex> lock(files_mutex);
    
    if (!file_exists(filename, group_id)) {
        response.type = ERROR;
        response.data = "File not found";
        return response;
    }
    
    std::string file_key = filename + ":" + group_id;
    const FileInfo& file_info = files[file_key];
    
    // Return file information and available peers
    std::ostringstream oss;
    oss << file_info.filename << ":" << file_info.group_id << ":" 
        << file_info.uploader << ":" << file_info.file_size << ":" 
        << file_info.sha1_hash << ":" << file_info.total_pieces << ":"
        << join_strings(file_info.peers_with_file, ",");
    
    response.type = SUCCESS;
    response.data = oss.str();
    
    std::cout << "File download requested: " << filename << " by " << msg.user_id << std::endl;
    return response;
}

Message FileTracker::list_files(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::string group_id = msg.data;
    
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::vector<std::string> file_list;
    for (const auto& pair : files) {
        const FileInfo& file_info = pair.second;
        if (group_id.empty() || file_info.group_id == group_id) {
            std::string file_info_str = file_info.filename + ":" + file_info.group_id + ":" +
                                      file_info.uploader + ":" + std::to_string(file_info.file_size) + ":" +
                                      std::to_string(file_info.peers_with_file.size());
            file_list.push_back(file_info_str);
        }
    }
    
    response.type = SUCCESS;
    response.data = join_strings(file_list, ",");
    
    return response;
}

Message FileTracker::get_peers_for_file(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::string filename = msg.data;
    
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::vector<std::string> peers;
    for (const auto& pair : files) {
        const FileInfo& file_info = pair.second;
        if (file_info.filename == filename) {
            peers.insert(peers.end(), file_info.peers_with_file.begin(), file_info.peers_with_file.end());
        }
    }
    
    // Remove duplicates
    std::sort(peers.begin(), peers.end());
    peers.erase(std::unique(peers.begin(), peers.end()), peers.end());
    
    response.type = SUCCESS;
    response.data = join_strings(peers, ",");
    
    return response;
}

bool FileTracker::register_file(const std::string& filename, const std::string& group_id, 
                               const std::string& uploader, long file_size, 
                               const std::string& sha1_hash, int total_pieces) {
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::string file_key = filename + ":" + group_id;
    
    if (file_exists(filename, group_id)) {
        return false;
    }
    
    FileInfo file_info;
    file_info.filename = filename;
    file_info.group_id = group_id;
    file_info.uploader = uploader;
    file_info.file_size = file_size;
    file_info.sha1_hash = sha1_hash;
    file_info.total_pieces = total_pieces;
    file_info.peers_with_file.push_back(uploader);
    
    files[file_key] = file_info;
    return true;
}

bool FileTracker::unregister_file(const std::string& filename, const std::string& group_id) {
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::string file_key = filename + ":" + group_id;
    auto it = files.find(file_key);
    
    if (it == files.end()) {
        return false;
    }
    
    files.erase(it);
    return true;
}

FileInfo FileTracker::get_file_info(const std::string& filename, const std::string& group_id) {
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::string file_key = filename + ":" + group_id;
    auto it = files.find(file_key);
    
    return it != files.end() ? it->second : FileInfo();
}

std::vector<FileInfo> FileTracker::get_files_in_group(const std::string& group_id) {
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::vector<FileInfo> group_files;
    for (const auto& pair : files) {
        const FileInfo& file_info = pair.second;
        if (file_info.group_id == group_id) {
            group_files.push_back(file_info);
        }
    }
    
    return group_files;
}

std::vector<FileInfo> FileTracker::get_files_by_user(const std::string& user_id) {
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::vector<FileInfo> user_files;
    for (const auto& pair : files) {
        const FileInfo& file_info = pair.second;
        if (file_info.uploader == user_id) {
            user_files.push_back(file_info);
        }
    }
    
    return user_files;
}

void FileTracker::add_peer(const std::string& filename, const std::string& user_id) {
    std::lock_guard<std::mutex> lock(files_mutex);
    add_peer_to_file(filename, user_id);
}

void FileTracker::remove_peer(const std::string& filename, const std::string& user_id) {
    std::lock_guard<std::mutex> lock(files_mutex);
    remove_peer_from_file(filename, user_id);
}

std::vector<std::string> FileTracker::get_file_peers(const std::string& filename) {
    std::lock_guard<std::mutex> lock(files_mutex);
    return get_peers_for_file(filename);
}

void FileTracker::save_files() {
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::ofstream file(files_file);
    if (!file.is_open()) {
        std::cerr << "Error opening files file for writing" << std::endl;
        return;
    }
    
    for (const auto& pair : files) {
        const FileInfo& file_info = pair.second;
        file << file_info.filename << ":" << file_info.group_id << ":" 
             << file_info.uploader << ":" << file_info.file_size << ":" 
             << file_info.sha1_hash << ":" << file_info.total_pieces << ":";
        
        for (size_t i = 0; i < file_info.peers_with_file.size(); ++i) {
            if (i > 0) file << ",";
            file << file_info.peers_with_file[i];
        }
        
        file << std::endl;
    }
    
    file.close();
}

void FileTracker::load_files() {
    std::lock_guard<std::mutex> lock(files_mutex);
    
    std::ifstream file(files_file);
    if (!file.is_open()) {
        std::cout << "No existing files file found, starting fresh" << std::endl;
        return;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        std::vector<std::string> parts = split_string(line, ':');
        if (parts.size() >= 6) {
            FileInfo file_info;
            file_info.filename = parts[0];
            file_info.group_id = parts[1];
            file_info.uploader = parts[2];
            file_info.file_size = std::stol(parts[3]);
            file_info.sha1_hash = parts[4];
            file_info.total_pieces = std::stoi(parts[5]);
            
            if (parts.size() > 6 && !parts[6].empty()) {
                file_info.peers_with_file = split_string(parts[6], ',');
            }
            
            std::string file_key = file_info.filename + ":" + file_info.group_id;
            files[file_key] = file_info;
        }
    }
    
    file.close();
    std::cout << "Loaded " << files.size() << " files" << std::endl;
}

void FileTracker::print_stats() {
    std::lock_guard<std::mutex> lock(files_mutex);
    
    long total_size = 0;
    for (const auto& pair : files) {
        total_size += pair.second.file_size;
    }
    
    std::cout << "Files: " << files.size() << std::endl;
    std::cout << "Total size: " << total_size << " bytes" << std::endl;
}

bool FileTracker::file_exists(const std::string& filename, const std::string& group_id) {
    std::string file_key = filename + ":" + group_id;
    return files.find(file_key) != files.end();
}

void FileTracker::add_peer_to_file(const std::string& filename, const std::string& user_id) {
    for (auto& pair : files) {
        FileInfo& file_info = pair.second;
        if (file_info.filename == filename) {
            auto it = std::find(file_info.peers_with_file.begin(), file_info.peers_with_file.end(), user_id);
            if (it == file_info.peers_with_file.end()) {
                file_info.peers_with_file.push_back(user_id);
            }
            break;
        }
    }
}

void FileTracker::remove_peer_from_file(const std::string& filename, const std::string& user_id) {
    for (auto& pair : files) {
        FileInfo& file_info = pair.second;
        if (file_info.filename == filename) {
            auto it = std::find(file_info.peers_with_file.begin(), file_info.peers_with_file.end(), user_id);
            if (it != file_info.peers_with_file.end()) {
                file_info.peers_with_file.erase(it);
            }
            break;
        }
    }
}

std::vector<std::string> FileTracker::get_peers_for_file(const std::string& filename) {
    std::vector<std::string> peers;
    for (const auto& pair : files) {
        const FileInfo& file_info = pair.second;
        if (file_info.filename == filename) {
            peers.insert(peers.end(), file_info.peers_with_file.begin(), file_info.peers_with_file.end());
        }
    }
    
    // Remove duplicates
    std::sort(peers.begin(), peers.end());
    peers.erase(std::unique(peers.begin(), peers.end()), peers.end());
    
    return peers;
}

std::vector<FileInfo> FileTracker::get_all_files() {
    std::lock_guard<std::mutex> lock(files_mutex);
    std::vector<FileInfo> file_list;
    for (const auto& pair : files) {
        file_list.push_back(pair.second);
    }
    return file_list;
}

int FileTracker::get_file_count() {
    std::lock_guard<std::mutex> lock(files_mutex);
    return files.size();
}

long FileTracker::get_total_file_size() {
    std::lock_guard<std::mutex> lock(files_mutex);
    long total_size = 0;
    for (const auto& pair : files) {
        total_size += pair.second.file_size;
    }
    return total_size;
}
