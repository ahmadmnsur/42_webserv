#ifndef DELETEHTTPPROCESSOR_HPP
#define DELETEHTTPPROCESSOR_HPP

#include "IHttpProcessor.hpp"
#include <unistd.h>
#include <cstdio>

class DeleteHttpProcessor : public IHttpProcessor {
public:
    virtual ~DeleteHttpProcessor() {}
    
    virtual bool canProcess(const HttpRequest& request) const;
    virtual HttpResponse process(const HttpRequest& request, 
                                const ServerConfig* server_config,
                                const Location* location) const;
                                
private:
    bool isValidFilename(const std::string& filename) const;
};

#endif