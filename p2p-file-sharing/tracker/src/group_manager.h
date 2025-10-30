#ifndef GROUP_MANAGER_H
#define GROUP_MANAGER_H

#include "../../common/src/common.h"
#include <unordered_map>
#include <mutex>
#include <fstream>

class GroupManager {
private:
    std::unordered_map<std::string, Group> groups;
    std::mutex groups_mutex;
    
    std::string groups_file = "data/groups.dat";
    
    // Helper functions
    bool group_exists(const std::string& group_id);
    bool user_in_group(const std::string& user_id, const std::string& group_id);
    bool is_group_owner(const std::string& user_id, const std::string& group_id);
    
public:
    GroupManager();
    ~GroupManager();
    
    // Group operations
    Message create_group(const Message& msg);
    Message join_group(const Message& msg);
    Message leave_group(const Message& msg);
    Message list_groups(const Message& msg);
    
    // Group management
    bool add_user_to_group(const std::string& user_id, const std::string& group_id);
    bool remove_user_from_group(const std::string& user_id, const std::string& group_id);
    std::vector<std::string> get_group_members(const std::string& group_id);
    std::vector<std::string> get_user_groups(const std::string& user_id);
    
    // Data persistence
    void save_groups();
    void load_groups();
    
    // Statistics
    void print_stats();
    
    // Getters
    Group get_group(const std::string& group_id);
    std::vector<Group> get_all_groups();
    int get_group_count();
};

#endif
