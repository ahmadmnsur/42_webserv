#ifndef HTTPPROCESSORFACTORY_HPP
#define HTTPPROCESSORFACTORY_HPP

#include "IHttpProcessor.hpp"
#include "GetHttpProcessor.hpp"
#include "PostHttpProcessor.hpp"
#include "DeleteHttpProcessor.hpp"
#include <vector>
#include <string>

class HttpProcessorFactory {
private:
    std::vector<IHttpProcessor*> _processors;
    
public:
    HttpProcessorFactory();
    ~HttpProcessorFactory();
    
    IHttpProcessor* getProcessor(const HttpRequest& request) const;
    void registerProcessor(IHttpProcessor* processor);
    
    // Non-copyable
private:
    HttpProcessorFactory(const HttpProcessorFactory&);
    HttpProcessorFactory& operator=(const HttpProcessorFactory&);
};

#endif