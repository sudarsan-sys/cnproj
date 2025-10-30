#ifndef USER_MANAGER_H
#define USER_MANAGER_H

#include "../../common/src/common.h"
#include <unordered_map>
#include <mutex>
#include <fstream>

class UserManager {
private:
    std::unordered_map<std::string, User> users;
    std::unordered_map<std::string, std::string> active_sessions; // session_id -> user_id
    std::mutex users_mutex;
    std::mutex sessions_mutex;
    
    std::string users_file = "data/users.dat";
    
    // Helper functions
    bool user_exists(const std::string& user_id);
    bool authenticate_user(const std::string& user_id, const std::string& password);
    std::string generate_session_id();
    bool is_valid_session(const std::string& session_id);
    std::string get_user_from_session(const std::string& session_id);
    
public:
    UserManager();
    ~UserManager();
    
    // User operations
    Message create_user(const Message& msg);
    Message login_user(const Message& msg);
    Message logout_user(const Message& msg);
    
    // Session management
    std::string create_session(const std::string& user_id);
    bool validate_session(const std::string& session_id);
    void remove_session(const std::string& session_id);
    
    // Data persistence
    void save_users();
    void load_users();
    
    // Statistics
    void print_stats();
    
    // Getters
    User get_user(const std::string& user_id);
    std::vector<User> get_all_users();
    int get_user_count();
    int get_active_session_count();
};

#endif
