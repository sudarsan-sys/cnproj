#include "user_manager.h"
#include "../../common/src/protocol.h"
#include <iostream>
#include <fstream>
#include <sstream>

UserManager::UserManager() {
    load_users();
}

UserManager::~UserManager() {
    save_users();
}

Message UserManager::create_user(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::vector<std::string> parts = split_string(msg.data, ':');
    if (parts.size() != 2) {
        response.type = ERROR;
        response.data = "Invalid message format";
        return response;
    }
    
    std::string user_id = parts[0];
    std::string password = parts[1];
    
    // Validate input
    if (!Protocol::validate_user_id(user_id)) {
        response.type = ERROR;
        response.data = "Invalid user ID (3-20 characters)";
        return response;
    }
    
    if (!Protocol::validate_password(password)) {
        response.type = ERROR;
        response.data = "Invalid password (minimum 6 characters)";
        return response;
    }
    
    std::lock_guard<std::mutex> lock(users_mutex);
    
    if (user_exists(user_id)) {
        response.type = ERROR;
        response.data = "User already exists";
        return response;
    }
    
    // Create new user
    User new_user;
    new_user.user_id = user_id;
    new_user.password = password;
    new_user.online = false;
    
    users[user_id] = new_user;
    
    response.type = SUCCESS;
    response.data = "User created successfully";
    
    std::cout << "User created: " << user_id << std::endl;
    return response;
}

Message UserManager::login_user(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::vector<std::string> parts = split_string(msg.data, ':');
    if (parts.size() != 2) {
        response.type = ERROR;
        response.data = "Invalid message format";
        return response;
    }
    
    std::string user_id = parts[0];
    std::string password = parts[1];
    
    std::lock_guard<std::mutex> lock(users_mutex);
    
    if (!user_exists(user_id)) {
        response.type = ERROR;
        response.data = "User does not exist";
        return response;
    }
    
    if (!authenticate_user(user_id, password)) {
        response.type = ERROR;
        response.data = "Invalid password";
        return response;
    }
    
    // Mark user as online
    users[user_id].online = true;
    
    // Create session
    std::string session_id = create_session(user_id);
    
    response.type = SUCCESS;
    response.data = session_id;
    
    std::cout << "User logged in: " << user_id << std::endl;
    return response;
}

Message UserManager::logout_user(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::string session_id = msg.data;
    
    std::lock_guard<std::mutex> lock(users_mutex);
    std::lock_guard<std::mutex> session_lock(sessions_mutex);
    
    if (!is_valid_session(session_id)) {
        response.type = ERROR;
        response.data = "Invalid session";
        return response;
    }
    
    std::string user_id = get_user_from_session(session_id);
    
    if (user_exists(user_id)) {
        users[user_id].online = false;
    }
    
    remove_session(session_id);
    
    response.type = SUCCESS;
    response.data = "Logged out successfully";
    
    std::cout << "User logged out: " << user_id << std::endl;
    return response;
}

std::string UserManager::create_session(const std::string& user_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex);
    
    std::string session_id = generate_session_id();
    active_sessions[session_id] = user_id;
    
    return session_id;
}

bool UserManager::validate_session(const std::string& session_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex);
    return is_valid_session(session_id);
}

void UserManager::remove_session(const std::string& session_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex);
    active_sessions.erase(session_id);
}

void UserManager::save_users() {
    std::lock_guard<std::mutex> lock(users_mutex);
    
    std::ofstream file(users_file);
    if (!file.is_open()) {
        std::cerr << "Error opening users file for writing" << std::endl;
        return;
    }
    
    for (const auto& pair : users) {
        const User& user = pair.second;
        file << user.user_id << ":" << user.password << ":" 
             << user.ip_address << ":" << user.port << ":" 
             << (user.online ? "1" : "0") << std::endl;
    }
    
    file.close();
}

void UserManager::load_users() {
    std::lock_guard<std::mutex> lock(users_mutex);
    
    std::ifstream file(users_file);
    if (!file.is_open()) {
        std::cout << "No existing users file found, starting fresh" << std::endl;
        return;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        std::vector<std::string> parts = split_string(line, ':');
        if (parts.size() >= 5) {
            User user;
            user.user_id = parts[0];
            user.password = parts[1];
            user.ip_address = parts[2];
            user.port = std::stoi(parts[3]);
            user.online = (parts[4] == "1");
            
            users[user.user_id] = user;
        }
    }
    
    file.close();
    std::cout << "Loaded " << users.size() << " users" << std::endl;
}

void UserManager::print_stats() {
    std::lock_guard<std::mutex> lock(users_mutex);
    std::lock_guard<std::mutex> session_lock(sessions_mutex);
    
    std::cout << "Users: " << users.size() << std::endl;
    std::cout << "Active sessions: " << active_sessions.size() << std::endl;
}

bool UserManager::user_exists(const std::string& user_id) {
    return users.find(user_id) != users.end();
}

bool UserManager::authenticate_user(const std::string& user_id, const std::string& password) {
    auto it = users.find(user_id);
    return it != users.end() && it->second.password == password;
}

std::string UserManager::generate_session_id() {
    return ::generate_session_id();
}

bool UserManager::is_valid_session(const std::string& session_id) {
    return active_sessions.find(session_id) != active_sessions.end();
}

std::string UserManager::get_user_from_session(const std::string& session_id) {
    auto it = active_sessions.find(session_id);
    return it != active_sessions.end() ? it->second : "";
}

User UserManager::get_user(const std::string& user_id) {
    std::lock_guard<std::mutex> lock(users_mutex);
    auto it = users.find(user_id);
    return it != users.end() ? it->second : User();
}

std::vector<User> UserManager::get_all_users() {
    std::lock_guard<std::mutex> lock(users_mutex);
    std::vector<User> user_list;
    for (const auto& pair : users) {
        user_list.push_back(pair.second);
    }
    return user_list;
}

int UserManager::get_user_count() {
    std::lock_guard<std::mutex> lock(users_mutex);
    return users.size();
}

int UserManager::get_active_session_count() {
    std::lock_guard<std::mutex> lock(sessions_mutex);
    return active_sessions.size();
}
