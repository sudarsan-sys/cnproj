#include "piece_manager.h"
#include <iostream>
#include <algorithm>
#include <random>

PieceManager::PieceManager() {
}

PieceManager::~PieceManager() {
    clear_all();
}

bool PieceManager::add_piece(const std::string& filename, int piece_index, const std::string& piece_data, const std::string& sha1_hash) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    // Create piece data
    PieceData piece(piece_index, piece_data, sha1_hash);
    
    // Verify piece hash
    if (!verify_piece(piece)) {
        std::cerr << "Piece verification failed for " << filename << " piece " << piece_index << std::endl;
        return false;
    }
    
    // Add piece to file
    file_pieces[filename][piece_index] = piece;
    
    std::cout << "Added piece " << piece_index << " for file " << filename << std::endl;
    return true;
}

bool PieceManager::has_piece(const std::string& filename, int piece_index) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        return false;
    }
    
    auto piece_it = file_it->second.find(piece_index);
    return piece_it != file_it->second.end() && piece_it->second.verified;
}

std::string PieceManager::get_piece(const std::string& filename, int piece_index) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        return "";
    }
    
    auto piece_it = file_it->second.find(piece_index);
    if (piece_it == file_it->second.end() || !piece_it->second.verified) {
        return "";
    }
    
    return piece_it->second.data;
}

bool PieceManager::verify_piece_hash(const std::string& filename, int piece_index, const std::string& expected_hash) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        return false;
    }
    
    auto piece_it = file_it->second.find(piece_index);
    if (piece_it == file_it->second.end()) {
        return false;
    }
    
    return piece_it->second.sha1_hash == expected_hash;
}

bool PieceManager::initialize_file(const std::string& filename, int total_pieces) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    // Initialize empty piece map for file
    file_pieces[filename] = std::map<int, PieceData>();
    
    std::cout << "Initialized file " << filename << " with " << total_pieces << " pieces" << std::endl;
    return true;
}

bool PieceManager::is_file_complete(const std::string& filename, int total_pieces) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        return false;
    }
    
    const auto& pieces = file_it->second;
    
    // Check if all pieces are present and verified
    for (int i = 0; i < total_pieces; ++i) {
        auto piece_it = pieces.find(i);
        if (piece_it == pieces.end() || !piece_it->second.verified) {
            return false;
        }
    }
    
    return true;
}

std::vector<int> PieceManager::get_missing_pieces(const std::string& filename, int total_pieces) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    std::vector<int> missing_pieces;
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        // All pieces are missing
        for (int i = 0; i < total_pieces; ++i) {
            missing_pieces.push_back(i);
        }
        return missing_pieces;
    }
    
    const auto& pieces = file_it->second;
    
    for (int i = 0; i < total_pieces; ++i) {
        auto piece_it = pieces.find(i);
        if (piece_it == pieces.end() || !piece_it->second.verified) {
            missing_pieces.push_back(i);
        }
    }
    
    return missing_pieces;
}

std::vector<int> PieceManager::get_available_pieces(const std::string& filename) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    std::vector<int> available_pieces;
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        return available_pieces;
    }
    
    const auto& pieces = file_it->second;
    
    for (const auto& piece_pair : pieces) {
        if (piece_pair.second.verified) {
            available_pieces.push_back(piece_pair.first);
        }
    }
    
    return available_pieces;
}

void PieceManager::add_piece_source(const std::string& filename, int piece_index, const std::string& source_ip) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        return;
    }
    
    auto piece_it = file_it->second.find(piece_index);
    if (piece_it != file_it->second.end()) {
        piece_it->second.sources.insert(source_ip);
    }
}

std::vector<std::string> PieceManager::get_piece_sources(const std::string& filename, int piece_index) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    std::vector<std::string> sources;
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        return sources;
    }
    
    auto piece_it = file_it->second.find(piece_index);
    if (piece_it != file_it->second.end()) {
        for (const auto& source : piece_it->second.sources) {
            sources.push_back(source);
        }
    }
    
    return sources;
}

std::string PieceManager::select_best_source(const std::string& filename, int piece_index) {
    std::vector<std::string> sources = get_piece_sources(filename, piece_index);
    
    if (sources.empty()) {
        return "";
    }
    
    // Simple random selection for now
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, sources.size() - 1);
    
    return sources[dis(gen)];
}

int PieceManager::get_piece_count(const std::string& filename) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        return 0;
    }
    
    int count = 0;
    for (const auto& piece_pair : file_it->second) {
        if (piece_pair.second.verified) {
            count++;
        }
    }
    
    return count;
}

double PieceManager::get_completion_percentage(const std::string& filename, int total_pieces) {
    if (total_pieces <= 0) {
        return 0.0;
    }
    
    int available_pieces = get_piece_count(filename);
    return (double)available_pieces / total_pieces * 100.0;
}

void PieceManager::print_piece_stats(const std::string& filename) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    auto file_it = file_pieces.find(filename);
    if (file_it == file_pieces.end()) {
        std::cout << "No pieces found for file: " << filename << std::endl;
        return;
    }
    
    const auto& pieces = file_it->second;
    int verified_pieces = 0;
    
    for (const auto& piece_pair : pieces) {
        if (piece_pair.second.verified) {
            verified_pieces++;
        }
    }
    
    std::cout << "\n=== Piece Statistics for " << filename << " ===" << std::endl;
    std::cout << "Total pieces: " << pieces.size() << std::endl;
    std::cout << "Verified pieces: " << verified_pieces << std::endl;
    std::cout << "Completion: " << get_completion_percentage(filename, pieces.size()) << "%" << std::endl;
    std::cout << "=====================================" << std::endl;
}

void PieceManager::remove_file(const std::string& filename) {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    auto it = file_pieces.find(filename);
    if (it != file_pieces.end()) {
        file_pieces.erase(it);
        std::cout << "Removed file from piece manager: " << filename << std::endl;
    }
}

void PieceManager::clear_all() {
    std::lock_guard<std::mutex> lock(pieces_mutex);
    
    file_pieces.clear();
    std::cout << "Cleared all pieces from piece manager" << std::endl;
}

bool PieceManager::verify_piece(const PieceData& piece) {
    std::string calculated_hash = FileUtils::calculate_piece_hash(piece.data);
    return calculated_hash == piece.sha1_hash;
}
