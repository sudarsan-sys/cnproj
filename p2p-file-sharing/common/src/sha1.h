#ifndef SHA1_H
#define SHA1_H

#include <string>
#include <fstream>
#include <cstdint>

class SHA1 {
private:
    uint32_t h[5];
    uint64_t message_length;
    uint8_t buffer[64];
    uint8_t buffer_length;
    
    void process_block();
    uint32_t left_rotate(uint32_t value, int amount);
    
public:
    SHA1();
    void reset();
    void update(const char* data, size_t length);
    std::string final();
    
    // Utility functions
    static std::string hash_file(const std::string& filepath);
    static std::string hash_string(const std::string& str);
};

#endif