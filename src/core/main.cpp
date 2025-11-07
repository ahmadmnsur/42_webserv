#include "config/ConfigParser.hpp"
#include "core/WebServer.hpp"
#include "core/SignalManager.hpp"
#include <iostream>

void printBanner() {
    std::cout << "\033[35m\033[1m" << std::endl;
    std::cout << "╔══════════════════════════════════════════════════════════════════════════════╗" << std::endl;
    std::cout << "║                                                                              ║" << std::endl;
    std::cout << "║                          🌐 WebServ HTTP Server                              ║" << std::endl;
    std::cout << "║                                                                              ║" << std::endl;
    std::cout << "║                                                                              ║" << std::endl;
    std::cout << "║                        Built with ❤️  by Ahmad & Fadel                        ║" << std::endl;
    std::cout << "║                                                                              ║" << std::endl;
    std::cout << "║           🚀 High-Performance HTTP Server Implementation                     ║" << std::endl;
    std::cout << "║               📡 Non-blocking I/O • 🔄 Keep-Alive • 🔧 CGI Support           ║" << std::endl;
    std::cout << "║                                                                              ║" << std::endl;
    std::cout << "╚══════════════════════════════════════════════════════════════════════════════╝" << std::endl;
    std::cout << "\033[0m" << std::endl;
}

int main(int argc, char* argv[]) {
    printBanner();
    
    SignalManager signalManager;
    if (!signalManager.setupSignals()) {
        std::cerr << "Failed to setup signal handlers" << std::endl;
        return 1;
    }
    
    
    // Override default with command line argument if provided
    if (argc != 2) {
        std::cout << "Correct usage: ./webserv [config file]" << std::endl;
        return 1;
    }

    std::string config_file = argv[1];
    
    std::cout << "Using config file: " << config_file << std::endl;

    ConfigParser parser;
    std::vector<ServerConfig> configs = parser.parse(config_file);

    if (parser.hasErrors()) {
        std::cerr << "Configuration file has errors. Please fix them and try again." << std::endl;
        return 1;
    }

    if (configs.empty()) {
        std::cerr << "No valid server configurations found!" << std::endl;
        return 1;
    }
    
    std::cout << "Parsed " << configs.size() << " server configuration(s):" << std::endl;
    for (size_t i = 0; i < configs.size(); ++i) {
        configs[i].print();  // Each ServerConfig can print its own details
    }

    try {
        WebServer server(configs, signalManager);
        
        if (!server.isValid()) {
            std::cerr << "Failed to create server - no valid listening sockets!" << std::endl;
            return 1;
        }
        
        server.run();
        
    } catch (const std::exception& e) {
        
        std::cerr << "Server error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}