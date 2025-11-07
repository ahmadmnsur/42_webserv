#include "core/WebServer.hpp"
#include <iostream>
#include <cstdlib>
#include <unistd.h>
#include <errno.h>
#include <cstring>


WebServer::WebServer(const std::vector<ServerConfig>& server_configs, const SignalManager& signal_manager) 
    : _configs(server_configs), _signal_manager(signal_manager) {
    _connection_handler.setServerConfigs(_configs);
    setupSockets();
}


WebServer::~WebServer() {
    cleanup();
}


void WebServer::cleanup() {
    for (size_t i = 0; i < _listen_sockets.size(); ++i) {
        _socket_manager.closeSocket(_listen_sockets[i]);
    }
    _listen_sockets.clear();
    _socket_to_config.clear();

    _poll_fds.clear();
}


bool WebServer::isValid() const {
    return !_listen_sockets.empty();
}

bool WebServer::isListenSocket(int fd) const {
    for (size_t i = 0; i < _listen_sockets.size(); ++i) {
        if (fd == _listen_sockets[i]) {
            return true;
        }
    }
    return false;
}


void WebServer::setupSockets() {
    for (size_t i = 0; i < _configs.size(); ++i) {
        int sock_fd = _socket_manager.createListenSocket(_configs[i].getHost(), _configs[i].getPort());
        if (sock_fd >= 0) {
            _listen_sockets.push_back(sock_fd);

            // Map listening socket to its server config index
            _socket_to_config[sock_fd] = i;

            // Create pollfd structure for this listening socket
            pollfd pfd;
            pfd.fd = sock_fd;
            pfd.events = POLLIN;  // Monitor for incoming connections
            pfd.revents = 0;
            _poll_fds.push_back(pfd);
        }
    }
    
    // Validate that we have at least one working listening socket
    if (_listen_sockets.empty()) {
        std::cerr << "No valid listening sockets created!" << std::endl;
        return;
    }
}


void WebServer::handleNewConnection(int listen_sock) {
    // Find which server config this listening socket belongs to
    size_t config_index = 0;
    std::map<int, size_t>::const_iterator it = _socket_to_config.find(listen_sock);
    if (it != _socket_to_config.end()) {
        config_index = it->second;
    }

    int client_sock = _connection_handler.acceptNewConnection(listen_sock, config_index);
    if (client_sock >= 0) {
        // Add new client socket to poll monitoring
        pollfd pfd;
        pfd.fd = client_sock;
        pfd.events = POLLIN;  // Initially monitor for incoming requests
        pfd.revents = 0;
        _poll_fds.push_back(pfd);
    }
}


void WebServer::updatePollEvents(int client_sock, short events) {
    for (size_t i = 0; i < _poll_fds.size(); ++i) {
        if (_poll_fds[i].fd == client_sock) {
            _poll_fds[i].events = events;
            break;
        }
    }
}


void WebServer::run() {
    std::cout << "Server running with " << _listen_sockets.size() << " listening sockets" << std::endl;

    while (!_signal_manager.isShutdownRequested()) {
        int poll_count = poll(&_poll_fds[0], _poll_fds.size(), 1000);
        if (poll_count < 0) {
            std::cerr << "Poll error occurred" << std::endl;
            break;
        }
        
        if (poll_count == 0) {
            std::vector<int> clients_needing_pollout = _connection_handler.checkEmptyRequestTimeouts();
            for (size_t i = 0; i < clients_needing_pollout.size(); ++i) {
                updatePollEvents(clients_needing_pollout[i], POLLIN | POLLOUT);
            }
            continue;
        }
        
        std::vector<int> clients_needing_pollout = _connection_handler.checkEmptyRequestTimeouts();
        for (size_t i = 0; i < clients_needing_pollout.size(); ++i) {
            updatePollEvents(clients_needing_pollout[i], POLLIN | POLLOUT);
        }
        
        for (size_t i = 0; i < _poll_fds.size() && !_signal_manager.isShutdownRequested(); ++i) {
            if (_poll_fds[i].revents == 0) {
                continue;
            }
            
            int fd = _poll_fds[i].fd;
           
            if (isListenSocket(fd)) {
                if (_poll_fds[i].revents & POLLIN) {
                    handleNewConnection(fd);
                }
            } else {
                if (_poll_fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                    std::cout << "Client " << fd << " error/hangup" << std::endl;
                    _connection_handler.removeClient(fd);
                    for (std::vector<pollfd>::iterator it = _poll_fds.begin(); it != _poll_fds.end(); ++it) {
                        if (it->fd == fd) {
                            _poll_fds.erase(it);
                            break;
                        }
                    }
                    --i;
                } else {
                    if (_poll_fds[i].revents & POLLIN) {
                        _connection_handler.handleClientRead(fd);
                        if (_connection_handler.hasClient(fd)) {
                            updatePollEvents(fd, POLLIN | POLLOUT);
                        }
                    }
                    // POLLOUT: Client socket ready to receive HTTP response
                    if (_poll_fds[i].revents & POLLOUT) {
                        _connection_handler.handleClientWrite(fd);
                        // If client was removed (response complete), clean up poll entry
                        if (!_connection_handler.hasClient(fd)) {
                            for (std::vector<pollfd>::iterator it = _poll_fds.begin(); it != _poll_fds.end(); ++it) {
                                if (it->fd == fd) {
                                    _poll_fds.erase(it);
                                    break;
                                }
                            }
                            --i;
                        }
                    }
                }
            }
        }
    }
}