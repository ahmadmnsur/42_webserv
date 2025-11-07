#ifndef WEBSERVER_HPP
#define WEBSERVER_HPP

#include "ServerConfig.hpp"
#include "ConnectionHandler.hpp"
#include "SocketManager.hpp"
#include "SignalManager.hpp"
#include <poll.h>
#include <vector>
#include <map>

class WebServer {
private:
    std::vector<ServerConfig> _configs;
    std::vector<int> _listen_sockets;
    std::vector<pollfd> _poll_fds;
    std::map<int, size_t> _socket_to_config;
    ConnectionHandler _connection_handler;
    SocketManager _socket_manager;
    const SignalManager& _signal_manager;
 
    void setupSockets();

    void handleNewConnection(int listen_sock);
 
    void updatePollEvents(int client_sock, short events);
 
    bool isListenSocket(int fd) const;

    void cleanup();
    
public:
 
    WebServer(const std::vector<ServerConfig>& server_configs, const SignalManager& signal_manager);
   
    ~WebServer();

    void run();

    bool isValid() const;
};

#endif