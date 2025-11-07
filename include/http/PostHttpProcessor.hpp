#ifndef POSTHTTPPROCESSOR_HPP
#define POSTHTTPPROCESSOR_HPP

#include "IHttpProcessor.hpp"
#include <fstream>
#include <cstdlib>
#include <sys/stat.h>

class PostHttpProcessor : public IHttpProcessor {
public:
    
    virtual ~PostHttpProcessor() {}
    

    virtual bool canProcess(const HttpRequest& request) const;
    
    virtual HttpResponse process(const HttpRequest& request, 
                                const ServerConfig* server_config,
                                const Location* location) const;
                                
private:
    
    HttpResponse handleFileUpload(const HttpRequest& request,
                                 const Location* location,
                                 const std::string& uri) const;
    

    std::string parseMultipartUpload(const std::string& body, 
                                   const std::string& content_type,
                                   std::string& filename) const;
};

#endif