#ifndef GETHTTPPROCESSOR_HPP
#define GETHTTPPROCESSOR_HPP

#include "IHttpProcessor.hpp"
#include <fstream>
#include <sys/stat.h>
#include <dirent.h>

class GetHttpProcessor : public IHttpProcessor {
public:

    virtual ~GetHttpProcessor() {}
    
    virtual bool canProcess(const HttpRequest& request) const;
    
    virtual HttpResponse process(const HttpRequest& request, 
                                const ServerConfig* server_config,
                                const Location* location) const;
                                
private:

    HttpResponse serveFile(const std::string& file_path) const;
    
    HttpResponse serveDirectory(const std::string& dir_path, 
                               const std::string& uri,
                               const Location* location) const;
    
    std::string generateDirectoryListing(const std::string& dir_path, 
                                        const std::string& uri) const;
};

#endif