#include "file_utils.h"
#include "sha1.h"
#include <fstream>
#include <iostream>
#include <filesystem>
#include <algorithm>

// File operations
bool FileUtils::file_exists(const std::string& filepath) {
    return std::filesystem::exists(filepath);
}

long FileUtils::get_file_size(const std::string& filepath) {
    if (!file_exists(filepath)) {
        return -1;
    }
    
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return -1;
    }
    
    return file.tellg();
}

std::string FileUtils::get_file_hash(const std::string& filepath) {
    if (!file_exists(filepath)) {
        return "";
    }
    
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return "";
    }
    
    SHA1 sha1;
    char buffer[BUFFER_SIZE];
    
    while (file.read(buffer, BUFFER_SIZE) || file.gcount() > 0) {
        sha1.update(buffer, file.gcount());
    }
    
    return sha1.final();
}

std::vector<std::string> FileUtils::split_file_into_pieces(const std::string& filepath, int piece_size) {
    std::vector<std::string> pieces;
    
    if (!file_exists(filepath)) {
        return pieces;
    }
    
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return pieces;
    }
    
    char buffer[piece_size];
    int piece_index = 0;
    
    while (file.read(buffer, piece_size) || file.gcount() > 0) {
        std::string piece_data(buffer, file.gcount());
        pieces.push_back(piece_data);
        piece_index++;
    }
    
    return pieces;
}

bool FileUtils::write_piece_to_file(const std::string& filepath, int piece_index, 
                                   const std::string& piece_data, int piece_size) {
    std::ofstream file(filepath, std::ios::binary | std::ios::in | std::ios::out);
    if (!file.is_open()) {
        // Create file if it doesn't exist
        file.open(filepath, std::ios::binary | std::ios::out);
        if (!file.is_open()) {
            return false;
        }
    }
    
    // Seek to the correct position
    file.seekp(piece_index * piece_size);
    file.write(piece_data.c_str(), piece_data.length());
    
    return file.good();
}

std::string FileUtils::read_piece_from_file(const std::string& filepath, int piece_index, int piece_size) {
    if (!file_exists(filepath)) {
        return "";
    }
    
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return "";
    }
    
    // Seek to the correct position
    file.seekg(piece_index * piece_size);
    
    char buffer[piece_size];
    file.read(buffer, piece_size);
    
    if (file.gcount() > 0) {
        return std::string(buffer, file.gcount());
    }
    
    return "";
}

// Directory operations
bool FileUtils::create_directory(const std::string& dirpath) {
    try {
        return std::filesystem::create_directories(dirpath);
    } catch (const std::exception& e) {
        std::cerr << "Error creating directory: " << e.what() << std::endl;
        return false;
    }
}

bool FileUtils::directory_exists(const std::string& dirpath) {
    return std::filesystem::exists(dirpath) && std::filesystem::is_directory(dirpath);
}

std::vector<std::string> FileUtils::list_files_in_directory(const std::string& dirpath) {
    std::vector<std::string> files;
    
    if (!directory_exists(dirpath)) {
        return files;
    }
    
    try {
        for (const auto& entry : std::filesystem::directory_iterator(dirpath)) {
            if (entry.is_regular_file()) {
                files.push_back(entry.path().filename().string());
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error listing directory: " << e.what() << std::endl;
    }
    
    return files;
}

// File validation
bool FileUtils::validate_piece_hash(const std::string& piece_data, const std::string& expected_hash) {
    SHA1 sha1;
    sha1.update(piece_data.c_str(), piece_data.length());
    std::string actual_hash = sha1.final();
    
    return actual_hash == expected_hash;
}

std::string FileUtils::calculate_piece_hash(const std::string& piece_data) {
    SHA1 sha1;
    sha1.update(piece_data.c_str(), piece_data.length());
    return sha1.final();
}

// File cleanup
bool FileUtils::delete_file(const std::string& filepath) {
    try {
        return std::filesystem::remove(filepath);
    } catch (const std::exception& e) {
        std::cerr << "Error deleting file: " << e.what() << std::endl;
        return false;
    }
}

bool FileUtils::cleanup_temp_files(const std::string& temp_dir) {
    if (!directory_exists(temp_dir)) {
        return true;
    }
    
    try {
        for (const auto& entry : std::filesystem::directory_iterator(temp_dir)) {
            if (entry.is_regular_file()) {
                std::filesystem::remove(entry.path());
            }
        }
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error cleaning temp files: " << e.what() << std::endl;
        return false;
    }
}