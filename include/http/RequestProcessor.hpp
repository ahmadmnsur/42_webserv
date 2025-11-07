#ifndef REQUESTPROCESSOR_HPP
#define REQUESTPROCESSOR_HPP

#include "HttpRequest.hpp"
#include "HttpResponse.hpp"
#include "ServerConfig.hpp"
#include "Location.hpp"
#include "HttpProcessorFactory.hpp"
#include "FileHandler.hpp"
#include "SessionApiHandler.hpp"
#include "CookieApiHandler.hpp"

class RequestProcessor {
private:
    HttpProcessorFactory _processor_factory;
    FileHandler _file_handler;
    SessionApiHandler _session_api_handler;
    CookieApiHandler _cookie_api_handler;
    const std::vector<ServerConfig>* _server_configs;
    
public:

    RequestProcessor();
    
    ~RequestProcessor();
    
    void setServerConfigs(const std::vector<ServerConfig>& configs);
   
    HttpResponse processRequest(const HttpRequest& request, size_t config_index);
    
private:
    
    const Location* findMatchingLocation(const std::string& uri, size_t config_index) const;
    
    const ServerConfig* getCurrentServerConfig(size_t config_index) const;
 
    HttpResponse createErrorResponse(int error_code) const;

    bool isMethodAllowed(const HttpRequest& request, const Location* location) const;

    bool isValidRequestSize(const HttpRequest& request, const Location* location, size_t config_index) const;
    
    RequestProcessor(const RequestProcessor&);
    RequestProcessor& operator=(const RequestProcessor&);
};

#endif