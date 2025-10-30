#include "sha1.h"
#include <sstream>
#include <iomanip>

// SHA1 implementation
SHA1::SHA1() {
    reset();
}

void SHA1::reset() {
    h[0] = 0x67452301;
    h[1] = 0xEFCDAB89;
    h[2] = 0x98BADCFE;
    h[3] = 0x10325476;
    h[4] = 0xC3D2E1F0;
    
    message_length = 0;
    buffer_length = 0;
}

void SHA1::update(const char* data, size_t length) {
    for (size_t i = 0; i < length; ++i) {
        buffer[buffer_length++] = data[i];
        message_length++;
        
        if (buffer_length == 64) {
            process_block();
            buffer_length = 0;
        }
    }
}

std::string SHA1::final() {
    // Add padding
    buffer[buffer_length++] = 0x80;
    
    if (buffer_length > 56) {
        while (buffer_length < 64) {
            buffer[buffer_length++] = 0;
        }
        process_block();
        buffer_length = 0;
    }
    
    while (buffer_length < 56) {
        buffer[buffer_length++] = 0;
    }
    
    // Add message length
    uint64_t bit_length = message_length * 8;
    for (int i = 0; i < 8; ++i) {
        buffer[56 + i] = (bit_length >> (56 - i * 8)) & 0xFF;
    }
    
    process_block();
    
    // Convert to hex string
    std::ostringstream oss;
    for (int i = 0; i < 5; ++i) {
        oss << std::hex << std::setfill('0') << std::setw(8) << h[i];
    }
    
    return oss.str();
}

void SHA1::process_block() {
    uint32_t w[80];
    
    // Break chunk into sixteen 32-bit big-endian words
    for (int i = 0; i < 16; ++i) {
        w[i] = (buffer[i * 4] << 24) | (buffer[i * 4 + 1] << 16) | 
               (buffer[i * 4 + 2] << 8) | buffer[i * 4 + 3];
    }
    
    // Extend the sixteen 32-bit words into eighty 32-bit words
    for (int i = 16; i < 80; ++i) {
        w[i] = left_rotate(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }
    
    // Initialize hash value for this chunk
    uint32_t a = h[0];
    uint32_t b = h[1];
    uint32_t c = h[2];
    uint32_t d = h[3];
    uint32_t e = h[4];
    
    // Main loop
    for (int i = 0; i < 80; ++i) {
        uint32_t f, k;
        
        if (i < 20) {
            f = (b & c) | ((~b) & d);
            k = 0x5A827999;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDC;
        } else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6;
        }
        
        uint32_t temp = left_rotate(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = left_rotate(b, 30);
        b = a;
        a = temp;
    }
    
    // Add this chunk's hash to result
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
}

uint32_t SHA1::left_rotate(uint32_t value, int amount) {
    return (value << amount) | (value >> (32 - amount));
}

// Utility function for file hashing
std::string SHA1::hash_file(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        return "";
    }
    
    SHA1 sha1;
    char buffer[4096];
    
    while (file.read(buffer, 4096) || file.gcount() > 0) {
        sha1.update(buffer, file.gcount());
    }
    
    return sha1.final();
}

// Utility function for string hashing
std::string SHA1::hash_string(const std::string& str) {
    SHA1 sha1;
    sha1.update(str.c_str(), str.length());
    return sha1.final();
}