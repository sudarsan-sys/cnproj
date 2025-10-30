#ifndef COMMON_H
#define COMMON_H

#include <string>
#include <vector>
#include <map>
#include <thread>
#include <mutex>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

// System Constants
#define DEFAULT_TRACKER_PORT 8080
#define DEFAULT_PEER_PORT 9090
#define PIECE_SIZE 524288  // 512KB pieces
#define MAX_CONNECTIONS 50
#define BUFFER_SIZE 4096

// Message Types
enum MessageType {
    USER_CREATE = 1,
    USER_LOGIN = 2,
    USER_LOGOUT = 3,
    GROUP_CREATE = 4,
    GROUP_JOIN = 5,
    GROUP_LEAVE = 6,
    GROUP_LIST = 7,
    FILE_UPLOAD = 8,
    FILE_DOWNLOAD = 9,
    FILE_LIST = 10,
    PEER_REQUEST = 11,
    PIECE_REQUEST = 12,
    PIECE_DATA = 13,
    SUCCESS = 100,
    ERROR = 101
};

// Data Structures
struct User {
    std::string user_id;
    std::string password;
    std::string ip_address;
    int port;
    bool online;
};

struct Group {
    std::string group_id;
    std::string owner;
    std::vector<std::string> members;
    std::vector<std::string> pending_requests;
};

struct FileInfo {
    std::string filename;
    std::string group_id;
    std::string uploader;
    long file_size;
    std::string sha1_hash;
    int total_pieces;
    std::vector<std::string> peers_with_file;
};

struct PieceInfo {
    int piece_index;
    std::string sha1_hash;
    int size;
};

struct Message {
    MessageType type;
    std::string user_id;
    std::string data;
    
    std::string serialize() const;
    static Message deserialize(const std::string& str);
};

// Utility Functions
std::string generate_session_id();
std::vector<std::string> split_string(const std::string& str, char delimiter);
std::string join_strings(const std::vector<std::string>& strings, const std::string& delimiter);
bool send_message(int socket, const Message& msg);
Message receive_message(int socket);
std::string get_current_timestamp();

#endif
