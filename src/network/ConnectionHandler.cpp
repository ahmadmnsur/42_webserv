#include "ConnectionHandler.hpp"
#include "HttpConstants.hpp"
#include <iostream>
#include <unistd.h>
#include <errno.h>
#include <cstring>
#include <ctime>
#include <map>
#include <sys/stat.h>
#include <cstdlib>
#include <cstdio>


ConnectionHandler::ConnectionHandler() {}


ConnectionHandler::~ConnectionHandler() {
    closeAllClients();
}


void ConnectionHandler::setServerConfigs(const std::vector<ServerConfig>& configs) {
    _request_processor.setServerConfigs(configs);
}


void ConnectionHandler::closeAllClients() {
    for (std::map<int, ClientData>::iterator it = _clients.begin();
         it != _clients.end(); ++it) {
        _socket_manager.closeSocket(it->first);
    }
    _clients.clear();
    _client_to_config.clear();
}

/*
 * Checks for clients with empty request timeouts
 * Called periodically to handle clients that connect but don't send data
 * Returns list of clients that need POLLOUT events
 */
std::vector<int> ConnectionHandler::checkEmptyRequestTimeouts() {
    time_t current_time = time(NULL);
    std::vector<int> clients_needing_pollout;
    
    for (std::map<int, ClientData>::iterator it = _clients.begin(); 
         it != _clients.end(); ++it) {
        int client_sock = it->first;
        ClientData& client = it->second;
        
        time_t last_activity_time = client.getLastActivityTime();
        time_t elapsed_since_activity = current_time - last_activity_time;
        
        // Check if client has been connected without sending data for too long
        if (client.getReadBuffer().empty() && client.getWriteBuffer().empty() && !client.isKeepAlive()) {
            if (elapsed_since_activity >= 10) {
                std::cout << "Empty request timeout from client " << client_sock << std::endl;
                
                HttpResponse response = HttpResponse::createBadRequestResponse();
                client.setWriteBuffer(response.toString());
                client.setBytesSent(0);
                
                // This client now needs POLLOUT events to send the response
                clients_needing_pollout.push_back(client_sock);
            }
        } else if (!client.getReadBuffer().empty() && client.getWriteBuffer().empty()) {
            HttpRequest request;
            std::string accumulated_data = client.getReadBuffer();
            
            if (request.parse(accumulated_data)) {
                if (request.isValid() && !request.isComplete()) {
                    std::cout << "Found incomplete request from client " << client_sock 
                              << " (elapsed: " << elapsed_since_activity << "s)" << std::endl;
                    
                    if (elapsed_since_activity >= 10) {
                        std::cout << "Incomplete request timeout from client " << client_sock << std::endl;
                        
                        HttpResponse response = HttpResponse::createRequestTimeoutResponse();
                        client.setWriteBuffer(response.toString());
                        client.setBytesSent(0);
                        
                        // This client now needs POLLOUT events to send the response
                        clients_needing_pollout.push_back(client_sock);
                    }
                }
            }
        }
    }
    
    return clients_needing_pollout;
}

/*
 * Accepts a new client connection on a listening socket
 * Sets the client socket to non-blocking mode and creates ClientData
 * Associates the connection with the appropriate server configuration
 * Returns the client socket file descriptor, or -1 on error
 */
int ConnectionHandler::acceptNewConnection(int listen_sock, size_t config_index) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    int client_sock = accept(listen_sock, (struct sockaddr*)&client_addr, &client_len);
    if (client_sock < 0) {
        std::cerr << "Error accepting connection" << std::endl;
        return -1;
    }
    
    int flags = fcntl(client_sock, F_GETFL, 0);
    if (flags < 0 || fcntl(client_sock, F_SETFL,
         flags | O_NONBLOCK) < 0) {
        std::cerr << "Error setting client socket non-blocking" << std::endl;
        _socket_manager.closeSocket(client_sock);
        return -1;
    }
    
    _clients[client_sock] = ClientData();
    _client_to_config[client_sock] = config_index;

    std::string client_ip = SocketManager::ipToString(client_addr);
    std::cout << "New connection from " << client_ip << ":" << ntohs(client_addr.sin_port)
              << " (fd: " << client_sock << ") using config " << config_index << std::endl;

    return client_sock;
}

/*
 * Processes incoming data from a client
 * Appends data to the client's read buffer and parses HTTP request
 * Creates appropriate HTTP response based on request
 */
void ConnectionHandler::processClientData(int client_sock, const char* buffer, ssize_t bytes_read) {
    _clients[client_sock].appendToReadBuffer(buffer, bytes_read);
    _clients[client_sock].updateLastActivity();
    
    std::cout << "Received " << bytes_read << " bytes from client " << client_sock << std::endl;
    
    if (handleEmptyRequest(client_sock, bytes_read)) {
        return;
    }
    
    HttpRequest request;
    std::string accumulated_data = _clients[client_sock].getReadBuffer();
    
    if (request.parse(accumulated_data)) {
        if (request.isValid()) {
            handleValidRequest(client_sock, request);
        } else {
            handleInvalidRequest(client_sock, request, accumulated_data);
        }
    } else {
        handleUnparsableRequest(client_sock, accumulated_data);
    }
}

/*
 * Handles reading data from a client socket
 * Receives data, processes it, or handles connection errors/disconnects
 * Uses non-blocking I/O
 */
void ConnectionHandler::handleClientRead(int client_sock) {
    char buffer[65536];
    ssize_t bytes_read = recv(client_sock, buffer, sizeof(buffer) - 1, 0);
    
    if (bytes_read > 0) {
        buffer[bytes_read] = '\0';
        processClientData(client_sock, buffer, bytes_read);
    } else if (bytes_read == 0) {
        // Client closed connection - check if we have any data to process
        std::string accumulated_data = _clients[client_sock].getReadBuffer();
        if (accumulated_data.empty()) {
            processClientData(client_sock, "", 0);
            return;
        }
        std::cout << "Client " << client_sock << " disconnected" << std::endl;
        removeClient(client_sock);
    } else {
        std::cerr << "Error reading from client " << client_sock << std::endl;
        removeClient(client_sock);
    }
}

/*
 * Handles writing data to a client socket
 * Sends pending response data and tracks bytes sent
 * Removes client when response is fully sent or on error
 */
void ConnectionHandler::handleClientWrite(int client_sock) {
    ClientData& client = _clients[client_sock];
    
    if (client.getBytesSent() >= client.getWriteBuffer().size()) {
        return;
    }
    
    ssize_t bytes_sent = send(client_sock, 
                             client.getWriteBuffer().c_str() + client.getBytesSent(),
                             client.getWriteBuffer().size() - client.getBytesSent(), 0);
    
    if (bytes_sent > 0) {
        client.setBytesSent(client.getBytesSent() + bytes_sent);
        std::cout << "Sent " << bytes_sent << " bytes to client " << client_sock << std::endl;
        
        if (client.getBytesSent() >= client.getWriteBuffer().size()) {
            std::cout << "Finished sending response to client " << client_sock << std::endl;
            
            if (client.isKeepAlive()) {
                std::cout << "Keeping connection alive for client " << client_sock << std::endl;
                client.clearReadBuffer();
                client.clearWriteBuffer();
                client.setBytesSent(0);
            } else {
                removeClient(client_sock);
            }
        }
    } else if (bytes_sent == 0) {
        std::cout << "Client " << client_sock << " closed connection during write" << std::endl;
        removeClient(client_sock);
    } else {
        std::cerr << "Error writing to client " << client_sock << std::endl;
        removeClient(client_sock);
    }
}

/*
 * Removes a client from the connection handler
 * Closes the socket and erases client data from the map
 */
void ConnectionHandler::removeClient(int client_sock) {
    _clients.erase(client_sock);
    _client_to_config.erase(client_sock);
    _socket_manager.closeSocket(client_sock);
    std::cout << "Removed client " << client_sock << std::endl;
}

bool ConnectionHandler::hasClient(int client_sock) const {
    return _clients.find(client_sock) != _clients.end();
}


ClientData& ConnectionHandler::getClient(int client_sock) {
    return _clients[client_sock];
}


const ClientData& ConnectionHandler::getClient(int client_sock) const {
    std::map<int, ClientData>::const_iterator it = _clients.find(client_sock);
    return it->second;
}


bool ConnectionHandler::handleEmptyRequest(int client_sock, ssize_t bytes_read) {
    std::string accumulated_data = _clients[client_sock].getReadBuffer();
    
    if (bytes_read == 0 && accumulated_data.empty()) {
        std::cout << "Empty request from client " << client_sock << std::endl;
        HttpResponse response = HttpResponse::createBadRequestResponse();
        _clients[client_sock].setWriteBuffer(response.toString());
        _clients[client_sock].setBytesSent(0);
        _clients[client_sock].clearReadBuffer();
        return true;
    }
    return false;
}


void ConnectionHandler::handleValidRequest(int client_sock, HttpRequest& request) {
    if (request.isComplete()) {
        handleCompleteRequest(client_sock, request);
    } else {
        handleIncompleteRequest(client_sock);
    }
}


void ConnectionHandler::handleCompleteRequest(int client_sock, HttpRequest& request) {
    std::cout << "Complete HTTP request: " << request.getMethod()
              << " " << request.getUri() << " " << request.getVersion() << std::endl;

    // Find the server config index for this client
    size_t config_index = 0;
    std::map<int, size_t>::const_iterator it = _client_to_config.find(client_sock);
    if (it != _client_to_config.end()) {
        config_index = it->second;
    }

    // Process the HTTP request and generate response
    HttpResponse response = _request_processor.processRequest(request, config_index);
    
    // Handle keep-alive connections
    bool should_keep_alive = request.isKeepAlive();
    if (should_keep_alive) {
        response.setConnection(true);
        _clients[client_sock].setKeepAlive(true);
    } else {
        response.setConnection(false);
        _clients[client_sock].setKeepAlive(false);
    }
    
    _clients[client_sock].setWriteBuffer(response.toString());
    _clients[client_sock].setBytesSent(0);
    
    // Handle remaining buffer for pipelined requests
    std::string accumulated_data = _clients[client_sock].getReadBuffer();
    processRemainingBuffer(client_sock, request, accumulated_data);
}

/*
 * Handles incomplete HTTP request
 */
void ConnectionHandler::handleIncompleteRequest(int client_sock) {
    std::cout << "Valid but incomplete HTTP request, waiting for body..." << std::endl;
    
    time_t current_time = time(NULL);
    time_t connection_time = _clients[client_sock].getConnectionTime();
    if (current_time - connection_time >= HttpConstants::IMMEDIATE_TIMEOUT_TEST) {
        std::cout << "Incomplete request immediate timeout from client " << client_sock << std::endl;
        HttpResponse response = HttpResponse::createRequestTimeoutResponse();
        _clients[client_sock].setWriteBuffer(response.toString());
        _clients[client_sock].setBytesSent(0);
        _clients[client_sock].clearReadBuffer();
    }
}

/*
 * Processes remaining buffer data for pipelined requests
 */
void ConnectionHandler::processRemainingBuffer(int client_sock, const HttpRequest& request, const std::string& accumulated_data) {
    size_t consumed_bytes = request.getBytesConsumed();
    
    if (consumed_bytes > 0 && consumed_bytes < accumulated_data.size()) {
        std::string remaining_data = accumulated_data.substr(consumed_bytes);
        
        bool has_meaningful_data = false;
        for (size_t i = 0; i < remaining_data.size(); ++i) {
            char c = remaining_data[i];
            if (c != '\r' && c != '\n' && c != ' ' && c != '\t') {
                has_meaningful_data = true;
                break;
            }
        }
        
        _clients[client_sock].clearReadBuffer();
        if (has_meaningful_data) {
            _clients[client_sock].appendToReadBuffer(remaining_data.c_str(), remaining_data.size());
            std::cout << "Pipelined request detected, keeping " << remaining_data.size() << " bytes" << std::endl;
        }
        _clients[client_sock].updateLastActivity();
    } else {
        _clients[client_sock].clearReadBuffer();
        _clients[client_sock].updateLastActivity();
    }
}


void ConnectionHandler::handleInvalidRequest(int client_sock, const HttpRequest& request, const std::string& accumulated_data) {
    std::cout << "Invalid HTTP request from client " << client_sock << std::endl;
    
    HttpResponse response;
    int error_code = request.getErrorCode();
    if (error_code == HttpConstants::STATUS_LENGTH_REQUIRED) {
        response = HttpResponse::createLengthRequiredResponse();
    } else {
        response = HttpResponse::createBadRequestResponse();
    }
    
    _clients[client_sock].setWriteBuffer(response.toString());
    _clients[client_sock].setBytesSent(0);
    
    // Process remaining buffer for partially parseable requests
    size_t consumed_bytes = request.getBytesConsumed();
    if (consumed_bytes > 0) {
        std::string remaining_data = accumulated_data.substr(consumed_bytes);
        _clients[client_sock].clearReadBuffer();
        if (!remaining_data.empty()) {
            _clients[client_sock].appendToReadBuffer(remaining_data.c_str(), remaining_data.size());
        }
    } else {
        _clients[client_sock].clearReadBuffer();
    }
}


void ConnectionHandler::handleUnparsableRequest(int client_sock, const std::string& accumulated_data) {
    if (isRequestMalformed(accumulated_data)) {
        std::cout << "Malformed HTTP request from client " << client_sock << std::endl;
        HttpResponse response = HttpResponse::createBadRequestResponse();
        _clients[client_sock].setWriteBuffer(response.toString());
        _clients[client_sock].setBytesSent(0);
        _clients[client_sock].clearReadBuffer();
    } else {
        std::cout << "Incomplete HTTP request, waiting for more data..." << std::endl;
    }
}


bool ConnectionHandler::isRequestMalformed(const std::string& accumulated_data) {
    // Check for header termination
    bool has_header_termination = (accumulated_data.find("\r\n\r\n") != std::string::npos ||
                                  accumulated_data.find("\n\n") != std::string::npos);
    
    if (accumulated_data.empty()) {
        return true;
    }
    
    bool has_meaningful_content = false;
    for (size_t i = 0; i < accumulated_data.size(); ++i) {
        char c = accumulated_data[i];
        if (c != '\r' && c != '\n' && c != ' ' && c != '\t') {
            has_meaningful_content = true;
            break;
        }
    }
    
    if (!has_meaningful_content) {
        return true;
    }
    
    // Only check for malformed structure if we have header termination
    if (!has_header_termination) {
        return false;  // Incomplete, not malformed
    }
    
    // Check if the first line looks like a valid HTTP request
    size_t first_line_end = accumulated_data.find('\n');
    if (first_line_end == std::string::npos) {
        return true;
    }
    
    std::string first_line = accumulated_data.substr(0, first_line_end);
    if (!first_line.empty() && first_line[first_line.length() - 1] == '\r') {
        first_line.erase(first_line.length() - 1);
    }
    
    // Check for proper structure (METHOD URI HTTP/VERSION)
    size_t first_space = first_line.find(' ');
    size_t second_space = (first_space != std::string::npos) ? first_line.find(' ', first_space + 1) : std::string::npos;
    
    if (first_space == std::string::npos || second_space == std::string::npos) {
        return true;
    }
    
    // Validate method and version
    std::string method = first_line.substr(0, first_space);
    std::string version = first_line.substr(second_space + 1);
    
    // Check method validity using existing HttpRequest implementation
    HttpRequest temp_request;
    if (!temp_request.isValidMethod(method)) {
        return true;
    }
    
    if (version != "HTTP/1.0" && version != "HTTP/1.1") {
        return true;
    }

    return false;
}