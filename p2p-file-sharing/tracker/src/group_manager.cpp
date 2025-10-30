#include "group_manager.h"
#include "../../common/src/protocol.h"
#include <iostream>
#include <fstream>
#include <algorithm>

GroupManager::GroupManager() {
    load_groups();
}

GroupManager::~GroupManager() {
    save_groups();
}

Message GroupManager::create_group(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::vector<std::string> parts = split_string(msg.data, ':');
    if (parts.size() != 2) {
        response.type = ERROR;
        response.data = "Invalid message format";
        return response;
    }
    
    std::string group_id = parts[0];
    std::string owner = parts[1];
    
    // Validate input
    if (!Protocol::validate_group_id(group_id)) {
        response.type = ERROR;
        response.data = "Invalid group ID (3-20 characters)";
        return response;
    }
    
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    if (group_exists(group_id)) {
        response.type = ERROR;
        response.data = "Group already exists";
        return response;
    }
    
    // Create new group
    Group new_group;
    new_group.group_id = group_id;
    new_group.owner = owner;
    new_group.members.push_back(owner); // Owner is automatically a member
    
    groups[group_id] = new_group;
    
    response.type = SUCCESS;
    response.data = "Group created successfully";
    
    std::cout << "Group created: " << group_id << " by " << owner << std::endl;
    return response;
}

Message GroupManager::join_group(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::vector<std::string> parts = split_string(msg.data, ':');
    if (parts.size() != 2) {
        response.type = ERROR;
        response.data = "Invalid message format";
        return response;
    }
    
    std::string group_id = parts[0];
    std::string user_id = parts[1];
    
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    if (!group_exists(group_id)) {
        response.type = ERROR;
        response.data = "Group does not exist";
        return response;
    }
    
    if (user_in_group(user_id, group_id)) {
        response.type = ERROR;
        response.data = "User already in group";
        return response;
    }
    
    // Add user to group
    groups[group_id].members.push_back(user_id);
    
    response.type = SUCCESS;
    response.data = "Joined group successfully";
    
    std::cout << "User " << user_id << " joined group " << group_id << std::endl;
    return response;
}

Message GroupManager::leave_group(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::vector<std::string> parts = split_string(msg.data, ':');
    if (parts.size() != 2) {
        response.type = ERROR;
        response.data = "Invalid message format";
        return response;
    }
    
    std::string group_id = parts[0];
    std::string user_id = parts[1];
    
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    if (!group_exists(group_id)) {
        response.type = ERROR;
        response.data = "Group does not exist";
        return response;
    }
    
    if (!user_in_group(user_id, group_id)) {
        response.type = ERROR;
        response.data = "User not in group";
        return response;
    }
    
    if (is_group_owner(user_id, group_id)) {
        response.type = ERROR;
        response.data = "Group owner cannot leave group";
        return response;
    }
    
    // Remove user from group
    auto& members = groups[group_id].members;
    members.erase(std::remove(members.begin(), members.end(), user_id), members.end());
    
    response.type = SUCCESS;
    response.data = "Left group successfully";
    
    std::cout << "User " << user_id << " left group " << group_id << std::endl;
    return response;
}

Message GroupManager::list_groups(const Message& msg) {
    Message response;
    response.user_id = msg.user_id;
    
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    std::vector<std::string> group_list;
    for (const auto& pair : groups) {
        const Group& group = pair.second;
        std::string group_info = group.group_id + ":" + group.owner + ":" + 
                                std::to_string(group.members.size());
        group_list.push_back(group_info);
    }
    
    response.type = SUCCESS;
    response.data = join_strings(group_list, ",");
    
    return response;
}

bool GroupManager::add_user_to_group(const std::string& user_id, const std::string& group_id) {
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    if (!group_exists(group_id) || user_in_group(user_id, group_id)) {
        return false;
    }
    
    groups[group_id].members.push_back(user_id);
    return true;
}

bool GroupManager::remove_user_from_group(const std::string& user_id, const std::string& group_id) {
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    if (!group_exists(group_id) || !user_in_group(user_id, group_id)) {
        return false;
    }
    
    auto& members = groups[group_id].members;
    members.erase(std::remove(members.begin(), members.end(), user_id), members.end());
    return true;
}

std::vector<std::string> GroupManager::get_group_members(const std::string& group_id) {
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    if (!group_exists(group_id)) {
        return std::vector<std::string>();
    }
    
    return groups[group_id].members;
}

std::vector<std::string> GroupManager::get_user_groups(const std::string& user_id) {
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    std::vector<std::string> user_groups;
    for (const auto& pair : groups) {
        const Group& group = pair.second;
        if (user_in_group(user_id, group.group_id)) {
            user_groups.push_back(group.group_id);
        }
    }
    
    return user_groups;
}

void GroupManager::save_groups() {
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    std::ofstream file(groups_file);
    if (!file.is_open()) {
        std::cerr << "Error opening groups file for writing" << std::endl;
        return;
    }
    
    for (const auto& pair : groups) {
        const Group& group = pair.second;
        file << group.group_id << ":" << group.owner << ":";
        
        for (size_t i = 0; i < group.members.size(); ++i) {
            if (i > 0) file << ",";
            file << group.members[i];
        }
        
        file << ":";
        
        for (size_t i = 0; i < group.pending_requests.size(); ++i) {
            if (i > 0) file << ",";
            file << group.pending_requests[i];
        }
        
        file << std::endl;
    }
    
    file.close();
}

void GroupManager::load_groups() {
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    std::ifstream file(groups_file);
    if (!file.is_open()) {
        std::cout << "No existing groups file found, starting fresh" << std::endl;
        return;
    }
    
    std::string line;
    while (std::getline(file, line)) {
        std::vector<std::string> parts = split_string(line, ':');
        if (parts.size() >= 3) {
            Group group;
            group.group_id = parts[0];
            group.owner = parts[1];
            
            if (parts.size() > 2 && !parts[2].empty()) {
                group.members = split_string(parts[2], ',');
            }
            
            if (parts.size() > 3 && !parts[3].empty()) {
                group.pending_requests = split_string(parts[3], ',');
            }
            
            groups[group.group_id] = group;
        }
    }
    
    file.close();
    std::cout << "Loaded " << groups.size() << " groups" << std::endl;
}

void GroupManager::print_stats() {
    std::lock_guard<std::mutex> lock(groups_mutex);
    
    std::cout << "Groups: " << groups.size() << std::endl;
}

bool GroupManager::group_exists(const std::string& group_id) {
    return groups.find(group_id) != groups.end();
}

bool GroupManager::user_in_group(const std::string& user_id, const std::string& group_id) {
    auto it = groups.find(group_id);
    if (it == groups.end()) {
        return false;
    }
    
    const auto& members = it->second.members;
    return std::find(members.begin(), members.end(), user_id) != members.end();
}

bool GroupManager::is_group_owner(const std::string& user_id, const std::string& group_id) {
    auto it = groups.find(group_id);
    return it != groups.end() && it->second.owner == user_id;
}

Group GroupManager::get_group(const std::string& group_id) {
    std::lock_guard<std::mutex> lock(groups_mutex);
    auto it = groups.find(group_id);
    return it != groups.end() ? it->second : Group();
}

std::vector<Group> GroupManager::get_all_groups() {
    std::lock_guard<std::mutex> lock(groups_mutex);
    std::vector<Group> group_list;
    for (const auto& pair : groups) {
        group_list.push_back(pair.second);
    }
    return group_list;
}

int GroupManager::get_group_count() {
    std::lock_guard<std::mutex> lock(groups_mutex);
    return groups.size();
}
