#include "common.h"
#include <random>
#include <chrono>
#include <iomanip>
#include <sstream>

// Message serialization/deserialization
std::string Message::serialize() const {
    std::ostringstream oss;
    oss << static_cast<int>(type) << "|" << user_id << "|" << data;
    return oss.str();
}

Message Message::deserialize(const std::string& str) {
    Message msg;
    std::vector<std::string> parts = split_string(str, '|');
    
    if (parts.size() >= 3) {
        msg.type = static_cast<MessageType>(std::stoi(parts[0]));
        msg.user_id = parts[1];
        msg.data = parts[2];
    }
    
    return msg;
}

// Utility functions
std::string generate_session_id() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    
    std::stringstream ss;
    ss << std::hex;
    for (int i = 0; i < 32; ++i) {
        ss << dis(gen);
    }
    return ss.str();
}

std::vector<std::string> split_string(const std::string& str, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(token);
    }
    
    return tokens;
}

std::string join_strings(const std::vector<std::string>& strings, const std::string& delimiter) {
    if (strings.empty()) return "";
    
    std::ostringstream oss;
    for (size_t i = 0; i < strings.size() - 1; ++i) {
        oss << strings[i] << delimiter;
    }
    oss << strings.back();
    
    return oss.str();
}

bool send_message(int socket, const Message& msg) {
    std::string serialized = msg.serialize();
    size_t length = serialized.length();
    
    // Send message length first
    if (send(socket, &length, sizeof(length), 0) < 0) {
        return false;
    }
    
    // Send message data
    if (send(socket, serialized.c_str(), length, 0) < 0) {
        return false;
    }
    
    return true;
}

Message receive_message(int socket) {
    Message msg;
    size_t length;
    
    // Receive message length
    if (recv(socket, &length, sizeof(length), 0) <= 0) {
        msg.type = ERROR;
        return msg;
    }
    
    // Receive message data
    std::vector<char> buffer(length + 1);
    if (recv(socket, buffer.data(), length, 0) <= 0) {
        msg.type = ERROR;
        return msg;
    }
    
    buffer[length] = '\0';
    std::string data(buffer.data());
    msg = Message::deserialize(data);
    
    return msg;
}

std::string get_current_timestamp() {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    
    return ss.str();
}