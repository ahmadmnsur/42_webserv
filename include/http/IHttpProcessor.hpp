#ifndef IHTTPPROCESSOR_HPP
#define IHTTPPROCESSOR_HPP

#include "HttpRequest.hpp"
#include "HttpResponse.hpp"
#include "ServerConfig.hpp"
#include "Location.hpp"

class IHttpProcessor {
public:
    virtual ~IHttpProcessor() {}
    
    virtual bool canProcess(const HttpRequest& request) const = 0;
    virtual HttpResponse process(const HttpRequest& request, 
                                const ServerConfig* server_config,
                                const Location* location) const = 0;
                                
protected:
    // Common utility methods
    std::string sanitizePath(const std::string& path) const;
    std::string getMimeType(const std::string& path) const;
    std::string urlDecode(const std::string& encoded) const;
    
    // CGI execution (shared between GET and POST processors)
    HttpResponse executeCgiScript(const HttpRequest& request,
                                 const std::string& script_path,
                                 const std::string& interpreter_path) const;
    
    // CGI utility methods
    bool isCgiScript(const std::string& uri, 
                    const Location* location,
                    std::string& interpreter_path) const;
    
    std::vector<std::string> buildCgiEnvironment(const HttpRequest& request,
                                               const std::string& script_path) const;
    
    HttpResponse parseCgiResponse(const std::string& cgi_output) const;
    std::string parseCgiOutput(const std::string& cgi_output) const;

private:
    // CGI helper methods
    bool setupCgiPipes(int pipefd_in[2], int pipefd_out[2]) const;
    void setupChildProcess(int pipefd_in[2], int pipefd_out[2]) const;
    bool executeScript(const std::string& interpreter_path,
                      const std::string& script_path,
                      const std::vector<std::string>& env_strings) const;
};

#endif