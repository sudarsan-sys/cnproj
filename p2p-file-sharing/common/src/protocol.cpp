#include "protocol.h"
#include "common.h"
#include <iostream>
#include <sstream>

// Protocol message handlers
std::string Protocol::create_user_message(const std::string& user_id, const std::string& password) {
    std::ostringstream oss;
    oss << user_id << ":" << password;
    return oss.str();
}

std::string Protocol::login_message(const std::string& user_id, const std::string& password) {
    std::ostringstream oss;
    oss << user_id << ":" << password;
    return oss.str();
}

std::string Protocol::create_group_message(const std::string& group_id, const std::string& owner) {
    std::ostringstream oss;
    oss << group_id << ":" << owner;
    return oss.str();
}

std::string Protocol::join_group_message(const std::string& group_id, const std::string& user_id) {
    std::ostringstream oss;
    oss << group_id << ":" << user_id;
    return oss.str();
}

std::string Protocol::upload_file_message(const std::string& filename, const std::string& group_id, 
                                         const std::string& uploader, long file_size, 
                                         const std::string& sha1_hash, int total_pieces) {
    std::ostringstream oss;
    oss << filename << ":" << group_id << ":" << uploader << ":" 
        << file_size << ":" << sha1_hash << ":" << total_pieces;
    return oss.str();
}

std::string Protocol::download_file_message(const std::string& filename, const std::string& group_id) {
    std::ostringstream oss;
    oss << filename << ":" << group_id;
    return oss.str();
}

std::string Protocol::peer_request_message(const std::string& filename, const std::string& requester_ip, int requester_port) {
    std::ostringstream oss;
    oss << filename << ":" << requester_ip << ":" << requester_port;
    return oss.str();
}

std::string Protocol::piece_request_message(const std::string& filename, int piece_index) {
    std::ostringstream oss;
    oss << filename << ":" << piece_index;
    return oss.str();
}

std::string Protocol::piece_data_message(const std::string& filename, int piece_index, 
                                        const std::string& data, const std::string& sha1_hash) {
    std::ostringstream oss;
    oss << filename << ":" << piece_index << ":" << sha1_hash << ":" << data.length();
    return oss.str();
}

// Response parsing
std::vector<std::string> Protocol::parse_user_list(const std::string& data) {
    return split_string(data, ',');
}

std::vector<std::string> Protocol::parse_group_list(const std::string& data) {
    return split_string(data, ',');
}

std::vector<std::string> Protocol::parse_file_list(const std::string& data) {
    return split_string(data, ',');
}

std::vector<std::string> Protocol::parse_peer_list(const std::string& data) {
    return split_string(data, ',');
}

FileInfo Protocol::parse_file_info(const std::string& data) {
    FileInfo file_info;
    std::vector<std::string> parts = split_string(data, ':');
    
    if (parts.size() >= 6) {
        file_info.filename = parts[0];
        file_info.group_id = parts[1];
        file_info.uploader = parts[2];
        file_info.file_size = std::stol(parts[3]);
        file_info.sha1_hash = parts[4];
        file_info.total_pieces = std::stoi(parts[5]);
        
        if (parts.size() > 6) {
            file_info.peers_with_file = split_string(parts[6], ',');
        }
    }
    
    return file_info;
}

PieceInfo Protocol::parse_piece_info(const std::string& data) {
    PieceInfo piece_info;
    std::vector<std::string> parts = split_string(data, ':');
    
    if (parts.size() >= 3) {
        piece_info.piece_index = std::stoi(parts[0]);
        piece_info.sha1_hash = parts[1];
        piece_info.size = std::stoi(parts[2]);
    }
    
    return piece_info;
}

// Error handling
std::string Protocol::create_error_message(const std::string& error_code, const std::string& description) {
    std::ostringstream oss;
    oss << error_code << ":" << description;
    return oss.str();
}

std::string Protocol::create_success_message(const std::string& data) {
    return data;
}

// Validation
bool Protocol::validate_user_id(const std::string& user_id) {
    return !user_id.empty() && user_id.length() >= 3 && user_id.length() <= 20;
}

bool Protocol::validate_password(const std::string& password) {
    return !password.empty() && password.length() >= 6;
}

bool Protocol::validate_group_id(const std::string& group_id) {
    return !group_id.empty() && group_id.length() >= 3 && group_id.length() <= 20;
}

bool Protocol::validate_filename(const std::string& filename) {
    return !filename.empty() && filename.length() <= 255;
}
