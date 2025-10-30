#ifndef TRACKER_H
#define TRACKER_H

#include "../../common/src/common.h"
#include "../../common/src/network_utils.h"
#include "user_manager.h"
#include "group_manager.h"
#include "file_tracker.h"

class Tracker {
private:
    int server_socket;
    int port;
    bool running;
    
    // Component managers
    UserManager* user_manager;
    GroupManager* group_manager;
    FileTracker* file_tracker;
    
    // Server operations
    void handle_client(int client_socket);
    void cleanup_client(int client_socket);
    Message process_message(const Message& msg);
    
    // Persistence
    void save_data();
    void load_data();
    
public:
    Tracker(int port = DEFAULT_TRACKER_PORT);
    ~Tracker();
    
    bool start();
    void stop();
    void run();
    
    // Statistics
    void print_stats();
};

#endif
