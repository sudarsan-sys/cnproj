#ifndef FILE_UTILS_H
#define FILE_UTILS_H

#include "common.h"
#include "sha1.h"

class FileUtils {
public:
    // File operations
    static bool file_exists(const std::string& filepath);
    static long get_file_size(const std::string& filepath);
    static std::string get_file_hash(const std::string& filepath);
    
    // Piece operations
    static std::vector<std::string> split_file_into_pieces(const std::string& filepath, int piece_size = PIECE_SIZE);
    static bool write_piece_to_file(const std::string& filepath, int piece_index, 
                                   const std::string& piece_data, int piece_size = PIECE_SIZE);
    static std::string read_piece_from_file(const std::string& filepath, int piece_index, int piece_size = PIECE_SIZE);
    
    // Directory operations
    static bool create_directory(const std::string& dirpath);
    static bool directory_exists(const std::string& dirpath);
    static std::vector<std::string> list_files_in_directory(const std::string& dirpath);
    
    // File validation
    static bool validate_piece_hash(const std::string& piece_data, const std::string& expected_hash);
    static std::string calculate_piece_hash(const std::string& piece_data);
    
    // File cleanup
    static bool delete_file(const std::string& filepath);
    static bool cleanup_temp_files(const std::string& temp_dir);
};

#endif