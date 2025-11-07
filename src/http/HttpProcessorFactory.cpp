#include "HttpProcessorFactory.hpp"

HttpProcessorFactory::HttpProcessorFactory() {
    // Register default processors
    _processors.push_back(new GetHttpProcessor());
    _processors.push_back(new PostHttpProcessor());
    _processors.push_back(new DeleteHttpProcessor());
}

HttpProcessorFactory::~HttpProcessorFactory() {
    // Clean up processors
    for (size_t i = 0; i < _processors.size(); ++i) {
        delete _processors[i];
    }
    _processors.clear();
}

IHttpProcessor* HttpProcessorFactory::getProcessor(const HttpRequest& request) const {
    for (size_t i = 0; i < _processors.size(); ++i) {
        if (_processors[i]->canProcess(request)) {
            return _processors[i];
        }
    }
    return NULL; // No suitable processor found
}

void HttpProcessorFactory::registerProcessor(IHttpProcessor* processor) {
    if (processor != NULL) {
        _processors.push_back(processor);
    }
}