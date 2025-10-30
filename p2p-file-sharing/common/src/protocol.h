#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "common.h"

class Protocol {
public:
    // Message creation functions
    static std::string create_user_message(const std::string& user_id, const std::string& password);
    static std::string login_message(const std::string& user_id, const std::string& password);
    static std::string create_group_message(const std::string& group_id, const std::string& owner);
    static std::string join_group_message(const std::string& group_id, const std::string& user_id);
    static std::string upload_file_message(const std::string& filename, const std::string& group_id, 
                                         const std::string& uploader, long file_size, 
                                         const std::string& sha1_hash, int total_pieces);
    static std::string download_file_message(const std::string& filename, const std::string& group_id);
    static std::string peer_request_message(const std::string& filename, const std::string& requester_ip, int requester_port);
    static std::string piece_request_message(const std::string& filename, int piece_index);
    static std::string piece_data_message(const std::string& filename, int piece_index, 
                                        const std::string& data, const std::string& sha1_hash);
    
    // Response parsing functions
    static std::vector<std::string> parse_user_list(const std::string& data);
    static std::vector<std::string> parse_group_list(const std::string& data);
    static std::vector<std::string> parse_file_list(const std::string& data);
    static std::vector<std::string> parse_peer_list(const std::string& data);
    static FileInfo parse_file_info(const std::string& data);
    static PieceInfo parse_piece_info(const std::string& data);
    
    // Error and success message creation
    static std::string create_error_message(const std::string& error_code, const std::string& description);
    static std::string create_success_message(const std::string& data);
    
    // Validation functions
    static bool validate_user_id(const std::string& user_id);
    static bool validate_password(const std::string& password);
    static bool validate_group_id(const std::string& group_id);
    static bool validate_filename(const std::string& filename);
};

#endif
