#ifndef PIECE_MANAGER_H
#define PIECE_MANAGER_H

#include "../../common/src/common.h"
#include "../../common/src/file_utils.h"
#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <set>

struct PieceData {
    int piece_index;
    std::string data;
    std::string sha1_hash;
    bool verified;
    std::set<std::string> sources; // IP addresses that have this piece
    
    PieceData() : piece_index(-1), verified(false) {}
    PieceData(int index, const std::string& piece_data, const std::string& hash)
        : piece_index(index), data(piece_data), sha1_hash(hash), verified(false) {}
};

class PieceManager {
private:
    std::map<std::string, std::map<int, PieceData>> file_pieces; // filename -> piece_index -> PieceData
    std::mutex pieces_mutex;
    
    // Piece operations
    bool verify_piece(const PieceData& piece);
    void add_piece_source(const std::string& filename, int piece_index, const std::string& source_ip);
    
public:
    PieceManager();
    ~PieceManager();
    
    // Piece management
    bool add_piece(const std::string& filename, int piece_index, const std::string& piece_data, const std::string& sha1_hash);
    bool has_piece(const std::string& filename, int piece_index);
    std::string get_piece(const std::string& filename, int piece_index);
    bool verify_piece_hash(const std::string& filename, int piece_index, const std::string& expected_hash);
    
    // File operations
    bool initialize_file(const std::string& filename, int total_pieces);
    bool is_file_complete(const std::string& filename, int total_pieces);
    std::vector<int> get_missing_pieces(const std::string& filename, int total_pieces);
    std::vector<int> get_available_pieces(const std::string& filename);
    
    // Piece sources
    void add_piece_source(const std::string& filename, int piece_index, const std::string& source_ip);
    std::vector<std::string> get_piece_sources(const std::string& filename, int piece_index);
    std::string select_best_source(const std::string& filename, int piece_index);
    
    // Statistics
    int get_piece_count(const std::string& filename);
    double get_completion_percentage(const std::string& filename, int total_pieces);
    void print_piece_stats(const std::string& filename);
    
    // Cleanup
    void remove_file(const std::string& filename);
    void clear_all();
};

#endif
