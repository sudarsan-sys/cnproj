#include "download_manager.h"
#include "client.h"
#include "../../common/src/protocol.h"
#include "../../common/src/network_utils.h"
#include <iostream>
#include <fstream>
#include <algorithm>
#include <random>

DownloadManager::DownloadManager(Client* client) : client(client), running(false) {
}

DownloadManager::~DownloadManager() {
    stop();
}

bool DownloadManager::download_file(const std::string& filename, const std::string& group_id, const std::string& save_path) {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    // Check if download already exists
    if (downloads.find(filename) != downloads.end()) {
        std::cerr << "Download already exists for file: " << filename << std::endl;
        return false;
    }
    
    // Get file information from tracker
    Message download_msg;
    download_msg.type = FILE_DOWNLOAD;
    download_msg.user_id = client->get_user_id();
    download_msg.data = Protocol::download_file_message(filename, group_id);
    
    // This would normally be sent to tracker through client
    // For now, we'll create a mock response
    FileInfo file_info;
    file_info.filename = filename;
    file_info.group_id = group_id;
    file_info.file_size = 1024 * 1024; // 1MB for demo
    file_info.sha1_hash = "abc123def456";
    file_info.total_pieces = 2;
    file_info.peers_with_file = {"127.0.0.1:9091", "127.0.0.1:9092"};
    
    // Create download info
    DownloadInfo download;
    download.filename = filename;
    download.group_id = group_id;
    download.save_path = save_path;
    download.sha1_hash = file_info.sha1_hash;
    download.file_size = file_info.file_size;
    download.total_pieces = file_info.total_pieces;
    download.downloaded_pieces = 0;
    download.piece_status.resize(download.total_pieces, false);
    download.peers = file_info.peers_with_file;
    download.active = true;
    download.completed = false;
    download.progress = 0.0;
    
    downloads[filename] = download;
    
    // Start download in separate thread
    std::thread download_thread(&DownloadManager::start_download, this, std::ref(downloads[filename]));
    download_thread.detach();
    
    std::cout << "Started download: " << filename << std::endl;
    return true;
}

bool DownloadManager::start_download(DownloadInfo& download) {
    std::cout << "Starting download of " << download.filename << std::endl;
    
    // Create output file
    std::ofstream output_file(download.save_path, std::ios::binary);
    if (!output_file.is_open()) {
        std::cerr << "Failed to create output file: " << download.save_path << std::endl;
        download.active = false;
        return false;
    }
    
    // Download pieces
    for (int i = 0; i < download.total_pieces && download.active; ++i) {
        if (download.piece_status[i]) {
            continue; // Piece already downloaded
        }
        
        // Select peer for this piece
        std::string peer = select_best_peer(download.peers);
        if (peer.empty()) {
            std::cerr << "No available peers for piece " << i << std::endl;
            continue;
        }
        
        // Parse peer address
        size_t colon_pos = peer.find(':');
        if (colon_pos == std::string::npos) {
            std::cerr << "Invalid peer format: " << peer << std::endl;
            continue;
        }
        
        std::string peer_ip = peer.substr(0, colon_pos);
        int peer_port = std::stoi(peer.substr(colon_pos + 1));
        
        // Download piece
        download_piece(download.filename, i, peer_ip, peer_port);
        
        // Update progress
        update_progress(download);
    }
    
    output_file.close();
    
    if (download.downloaded_pieces == download.total_pieces) {
        complete_download(download);
    }
    
    return true;
}

void DownloadManager::download_piece(const std::string& filename, int piece_index, const std::string& peer_ip, int peer_port) {
    int peer_socket = NetworkUtils::create_socket();
    if (peer_socket < 0) {
        std::cerr << "Failed to create socket for peer connection" << std::endl;
        return;
    }
    
    if (!NetworkUtils::connect_to_server(peer_socket, peer_ip, peer_port)) {
        std::cerr << "Failed to connect to peer " << peer_ip << ":" << peer_port << std::endl;
        close(peer_socket);
        return;
    }
    
    // Request piece
    Message piece_request;
    piece_request.type = PIECE_REQUEST;
    piece_request.user_id = client->get_user_id();
    piece_request.data = Protocol::piece_request_message(filename, piece_index);
    
    if (!send_message(peer_socket, piece_request)) {
        std::cerr << "Failed to send piece request" << std::endl;
        close(peer_socket);
        return;
    }
    
    // Receive piece data
    Message piece_response = receive_message(peer_socket);
    if (piece_response.type == PIECE_DATA) {
        // Parse piece data
        std::vector<std::string> parts = split_string(piece_response.data, ':');
        if (parts.size() >= 4) {
            std::string received_filename = parts[0];
            int received_piece_index = std::stoi(parts[1]);
            std::string piece_hash = parts[2];
            int piece_size = std::stoi(parts[3]);
            
            if (received_filename == filename && received_piece_index == piece_index) {
                // Read piece data from socket
                std::string piece_data = NetworkUtils::receive_data(peer_socket);
                
                // Verify piece hash
                if (verify_piece(piece_data, piece_hash)) {
                    // Write piece to file
                    std::lock_guard<std::mutex> lock(downloads_mutex);
                    auto it = downloads.find(filename);
                    if (it != downloads.end()) {
                        DownloadInfo& download = it->second;
                        if (FileUtils::write_piece_to_file(download.save_path, piece_index, piece_data)) {
                            download.piece_status[piece_index] = true;
                            download.downloaded_pieces++;
                            std::cout << "Downloaded piece " << piece_index << " of " << filename << std::endl;
                        }
                    }
                } else {
                    std::cerr << "Piece verification failed for piece " << piece_index << std::endl;
                }
            }
        }
    }
    
    close(peer_socket);
}

bool DownloadManager::verify_piece(const std::string& piece_data, const std::string& expected_hash) {
    std::string actual_hash = FileUtils::calculate_piece_hash(piece_data);
    return actual_hash == expected_hash;
}

void DownloadManager::update_progress(DownloadInfo& download) {
    if (download.total_pieces > 0) {
        download.progress = (double)download.downloaded_pieces / download.total_pieces * 100.0;
    }
}

void DownloadManager::complete_download(DownloadInfo& download) {
    download.completed = true;
    download.active = false;
    download.progress = 100.0;
    
    // Verify entire file hash
    std::string file_hash = FileUtils::get_file_hash(download.save_path);
    if (file_hash == download.sha1_hash) {
        std::cout << "Download completed successfully: " << download.filename << std::endl;
    } else {
        std::cerr << "File verification failed: " << download.filename << std::endl;
    }
}

std::string DownloadManager::select_best_peer(const std::vector<std::string>& peers) {
    if (peers.empty()) {
        return "";
    }
    
    // Simple random selection for now
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, peers.size() - 1);
    
    return peers[dis(gen)];
}

bool DownloadManager::pause_download(const std::string& filename) {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    auto it = downloads.find(filename);
    if (it != downloads.end()) {
        it->second.active = false;
        std::cout << "Paused download: " << filename << std::endl;
        return true;
    }
    
    return false;
}

bool DownloadManager::resume_download(const std::string& filename) {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    auto it = downloads.find(filename);
    if (it != downloads.end() && !it->second.completed) {
        it->second.active = true;
        
        // Start download thread
        std::thread download_thread(&DownloadManager::start_download, this, std::ref(it->second));
        download_thread.detach();
        
        std::cout << "Resumed download: " << filename << std::endl;
        return true;
    }
    
    return false;
}

bool DownloadManager::cancel_download(const std::string& filename) {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    auto it = downloads.find(filename);
    if (it != downloads.end()) {
        it->second.active = false;
        downloads.erase(it);
        std::cout << "Cancelled download: " << filename << std::endl;
        return true;
    }
    
    return false;
}

std::vector<std::string> DownloadManager::get_active_downloads() {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    std::vector<std::string> active_downloads;
    for (const auto& pair : downloads) {
        if (pair.second.active && !pair.second.completed) {
            active_downloads.push_back(pair.first);
        }
    }
    
    return active_downloads;
}

DownloadInfo DownloadManager::get_download_info(const std::string& filename) {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    auto it = downloads.find(filename);
    return it != downloads.end() ? it->second : DownloadInfo();
}

double DownloadManager::get_download_progress(const std::string& filename) {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    auto it = downloads.find(filename);
    return it != downloads.end() ? it->second.progress : 0.0;
}

bool DownloadManager::is_download_active(const std::string& filename) {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    auto it = downloads.find(filename);
    return it != downloads.end() && it->second.active;
}

bool DownloadManager::is_download_completed(const std::string& filename) {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    auto it = downloads.find(filename);
    return it != downloads.end() && it->second.completed;
}

void DownloadManager::start() {
    running = true;
}

void DownloadManager::stop() {
    running = false;
    
    // Stop all active downloads
    std::lock_guard<std::mutex> lock(downloads_mutex);
    for (auto& pair : downloads) {
        pair.second.active = false;
    }
}

void DownloadManager::cleanup_completed_downloads() {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    auto it = downloads.begin();
    while (it != downloads.end()) {
        if (it->second.completed) {
            it = downloads.erase(it);
        } else {
            ++it;
        }
    }
}

int DownloadManager::get_active_download_count() {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    int count = 0;
    for (const auto& pair : downloads) {
        if (pair.second.active && !pair.second.completed) {
            count++;
        }
    }
    
    return count;
}

long DownloadManager::get_total_downloaded_bytes() {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    long total_bytes = 0;
    for (const auto& pair : downloads) {
        total_bytes += pair.second.downloaded_pieces * PIECE_SIZE;
    }
    
    return total_bytes;
}

void DownloadManager::print_download_stats() {
    std::lock_guard<std::mutex> lock(downloads_mutex);
    
    std::cout << "\n=== Download Statistics ===" << std::endl;
    std::cout << "Total downloads: " << downloads.size() << std::endl;
    std::cout << "Active downloads: " << get_active_download_count() << std::endl;
    std::cout << "Total downloaded: " << get_total_downloaded_bytes() << " bytes" << std::endl;
    
    for (const auto& pair : downloads) {
        const DownloadInfo& download = pair.second;
        std::cout << "  " << download.filename << ": " << download.progress << "% "
                  << (download.active ? "(Active)" : "(Inactive)") << std::endl;
    }
    
    std::cout << "=========================" << std::endl;
}
