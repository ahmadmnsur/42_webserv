#ifndef CONNECTIONHANDLER_HPP
#define CONNECTIONHANDLER_HPP

#include "ClientData.hpp"
#include "SocketManager.hpp"
#include "HttpRequest.hpp"
#include "HttpResponse.hpp"
#include "ServerConfig.hpp"
#include "RequestProcessor.hpp"
#include "HttpConstants.hpp"
#include <map>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>

class ConnectionHandler {
private:
    std::map<int, ClientData> _clients;
    std::map<int, size_t> _client_to_config;
    SocketManager _socket_manager;
    RequestProcessor _request_processor;
    
    void processClientData(int client_sock, const char* buffer, ssize_t bytes_read);

    bool handleEmptyRequest(int client_sock, ssize_t bytes_read);

    void handleValidRequest(int client_sock, HttpRequest& request);

    void handleInvalidRequest(int client_sock, const HttpRequest& request, const std::string& accumulated_data);

    void handleUnparsableRequest(int client_sock, const std::string& accumulated_data);

    void handleCompleteRequest(int client_sock, HttpRequest& request);

    void handleIncompleteRequest(int client_sock);

    void processRemainingBuffer(int client_sock, const HttpRequest& request, const std::string& accumulated_data);

    bool isRequestMalformed(const std::string& accumulated_data);

public:

    ConnectionHandler();
 
    ~ConnectionHandler();

    void setServerConfigs(const std::vector<ServerConfig>& configs);

    int acceptNewConnection(int listen_sock, size_t config_index);
    
    void handleClientRead(int client_sock);

    void handleClientWrite(int client_sock);

    void removeClient(int client_sock);

    void closeAllClients();

    std::vector<int> checkEmptyRequestTimeouts();

    bool hasClient(int client_sock) const;

    ClientData& getClient(int client_sock);

    const ClientData& getClient(int client_sock) const;
};

#endif