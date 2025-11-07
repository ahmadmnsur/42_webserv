#include "SocketManager.hpp"
#include <iostream>
#include <sstream>
#include <cstdio>
#include <algorithm>

SocketManager::SocketManager() {}

SocketManager::~SocketManager() {}

bool SocketManager::parseIPAddress(const std::string& host, struct sockaddr_in& addr) {
    // Handle wildcard address for binding to all interfaces
    if (host == "0.0.0.0" || host.empty()) {
        addr.sin_addr.s_addr = INADDR_ANY;
        return true;
    }
    
    // Manual IPv4 address parsing
    std::stringstream ss(host);
    std::string token;
    unsigned int ip_parts[4];
    int count = 0;
    
    // Split by dots and parse each octet
    while (std::getline(ss, token, '.') && count < 4) {
        std::stringstream token_ss(token);
        token_ss >> ip_parts[count];
        
        // Validate octet: must be numeric and in range 0-255
        if (token_ss.fail() || !token_ss.eof() || ip_parts[count] > 255) {
            std::cerr << "Invalid IP address format: " << host << std::endl;
            return false;
        }
        count++;
    }
    
    if (count != 4) {
        std::cerr << "Invalid IP address format: " << host << std::endl;
        return false;
    }
    // Convert the IP Address to Network Byte Order
    addr.sin_addr.s_addr = htonl((ip_parts[0] << 24) | (ip_parts[1] << 16) | 
                                (ip_parts[2] << 8) | ip_parts[3]);
    return true;
}

bool SocketManager::setSocketOptions(int sock_fd) {
    int opt = 1;
    if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::cerr << "Error setting SO_REUSEADDR" << std::endl;
        return false;
    }
    return true;
}

bool SocketManager::setNonBlocking(int sock_fd) {
    int flags = fcntl(sock_fd, F_GETFL);  // Get file flags
    if (flags < 0 || fcntl(sock_fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        std::cerr << "Error setting non-blocking" << std::endl;
        return false;
    }
    return true;
}

int SocketManager::createListenSocket(const std::string& host, int port) {
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0); // AF_INET for ipv4; SOCK_STREAM for TCP
    if (sock_fd < 0) {
        std::cerr << "Error creating socket" << std::endl;
        return -1;
    }
    
    if (!setSocketOptions(sock_fd)) {
        close(sock_fd);
        return -1;
    }
    
    if (!setNonBlocking(sock_fd)) {
        close(sock_fd);
        return -1;
    }
    
    struct sockaddr_in addr;
    std::fill(reinterpret_cast<char*>(&addr), reinterpret_cast<char*>(&addr) + sizeof(addr), 0);
    addr.sin_family = AF_INET; // family IPV4
    addr.sin_port = htons(port); // convert port to byte order for netwrok
    
    if (!parseIPAddress(host, addr)) {
        close(sock_fd);
        return -1;
    }
    
    if (bind(sock_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "Error binding to " << host << ":" << port << std::endl;
        close(sock_fd);
        return -1;
    }
    
    if (listen(sock_fd, 128) < 0) {
        std::cerr << "Error listening on socket" << std::endl;
        close(sock_fd);
        return -1;
    }
    
    std::cout << "Listening on " << host << ":" << port << std::endl;
    return sock_fd;
}

void SocketManager::closeSocket(int sock_fd) {
    close(sock_fd);
}

/*
 * Converts a sockaddr_in IP address to a human-readable string
 * Extracts individual bytes and formats them as dotted decimal notation
 * Returns the IP address as a string (e.g., "192.168.1.1")
 */
std::string SocketManager::ipToString(const struct sockaddr_in& addr) {
    unsigned char* ip_bytes = (unsigned char*)&addr.sin_addr.s_addr;
    std::stringstream ss;
    ss << (int)ip_bytes[0] << "." << (int)ip_bytes[1] << "." 
       << (int)ip_bytes[2] << "." << (int)ip_bytes[3];
    return ss.str();
}