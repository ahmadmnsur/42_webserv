#include "RequestProcessor.hpp"
#include "HttpException.hpp"
#include <iostream>

RequestProcessor::RequestProcessor() : _server_configs(NULL) {
}

RequestProcessor::~RequestProcessor() {
}

void RequestProcessor::setServerConfigs(const std::vector<ServerConfig>& configs) {
    _server_configs = &configs;
}

HttpResponse RequestProcessor::processRequest(const HttpRequest& request, size_t config_index) {
    try {
        std::string method = request.getMethod();
        std::string uri = request.getUri();

        // Sanitize path to prevent directory traversal attacks
        std::string sanitized_uri = _file_handler.sanitizePath(uri);
        if (sanitized_uri.empty()) {
            throw BadRequestException("Malformed path");
        }

        // Handle session API requests
        if (sanitized_uri == "/session-api" || sanitized_uri.find("/session-api/") == 0) {
            return _session_api_handler.handleSessionApi(request);
        }

        // Handle cookie API requests
        if (sanitized_uri == "/cookie-api" || sanitized_uri.find("/cookie-api/") == 0) {
            return _cookie_api_handler.handleCookieApi(request);
        }

        // Find matching location using the specific server configuration
        const Location* location = findMatchingLocation(sanitized_uri, config_index);
        if (!location) {
            throw NotFoundException("No matching location found");
        }

        // Check for redirect before processing methods
        if (!location->getRedirect().empty()) {
            return HttpResponse::createRedirectResponse(location->getRedirect());
        }

        // Check if method is allowed for this location
        if (!isMethodAllowed(request, location)) {
            throw MethodNotAllowedException("Method not allowed");
        }

        // Validate request size
        if (!isValidRequestSize(request, location, config_index)) {
            throw RequestEntityTooLargeException("Request entity too large");
        }

        // Get the appropriate processor using Strategy pattern
        IHttpProcessor* processor = _processor_factory.getProcessor(request);
        if (!processor) {
            throw NotImplementedException("Method not implemented");
        }

        // Process the request using the selected processor
        const ServerConfig* server_config = getCurrentServerConfig(config_index);
        return processor->process(request, server_config, location);
        
    } catch (const HttpException& e) {
        std::cerr << "HTTP Exception: " << e.what() << std::endl;
        return createErrorResponse(e.getStatusCode());
    } catch (const std::exception& e) {
        std::cerr << "Standard Exception: " << e.what() << std::endl;
        return createErrorResponse(500);
    } catch (...) {
        std::cerr << "Unknown Exception occurred" << std::endl;
        return createErrorResponse(500);
    }
}

const Location* RequestProcessor::findMatchingLocation(const std::string& uri, size_t config_index) const {
    if (!_server_configs) {
        return NULL;
    }

    if (config_index >= _server_configs->size()) {
        return NULL;
    }

    const ServerConfig& config = (*_server_configs)[config_index];
    const std::vector<Location>& locations = config.getLocations();
    
    // Find the longest matching location path
    const Location* best_match = NULL;
    size_t best_match_length = 0;
    
    for (size_t i = 0; i < locations.size(); ++i) {
        const std::string& location_path = locations[i].getPath();
        
        // Check if URI starts with location path
        if (uri.find(location_path) == 0) {
            // Exact match or path ends with '/' or followed by '/'
            if (uri.length() == location_path.length() ||
                location_path[location_path.length() - 1] == '/' ||
                (uri.length() > location_path.length() && uri[location_path.length()] == '/')) {
                
                if (location_path.length() > best_match_length) {
                    best_match = &locations[i];
                    best_match_length = location_path.length();
                }
            }
        }
    }
    
    return best_match;
}

const ServerConfig* RequestProcessor::getCurrentServerConfig(size_t config_index) const {
    if (!_server_configs || config_index >= _server_configs->size()) {
        return NULL;
    }

    return &(*_server_configs)[config_index];
}

HttpResponse RequestProcessor::createErrorResponse(int error_code) const {
    switch (error_code) {
        case 400:
            return HttpResponse::createBadRequestResponse();
        case 403:
            return HttpResponse::createForbiddenResponse();
        case 404:
            return HttpResponse::createNotFoundResponse();
        case 405:
            return HttpResponse::createMethodNotAllowedResponse(std::vector<std::string>());
        case 408:
            return HttpResponse::createRequestTimeoutResponse();
        case 411:
            return HttpResponse::createLengthRequiredResponse();
        case 413:
            return HttpResponse::createRequestEntityTooLargeResponse();
        case 500:
            return HttpResponse::createServerErrorResponse();
        default:
            return HttpResponse::createServerErrorResponse();
    }
}

bool RequestProcessor::isMethodAllowed(const HttpRequest& request, const Location* location) const {
    if (!location) {
        return false;
    }
    
    const std::string& method = request.getMethod();
    const std::vector<std::string>& allowed_methods = location->getMethods();
    
    // Check if method is directly allowed
    for (size_t i = 0; i < allowed_methods.size(); ++i) {
        if (allowed_methods[i] == method) {
            return true;
        }
    }
    
    // Allow HEAD if GET is allowed (HTTP/1.1 requirement)
    if (method == "HEAD") {
        for (size_t i = 0; i < allowed_methods.size(); ++i) {
            if (allowed_methods[i] == "GET") {
                return true;
            }
        }
    }
    
    return false;
}

bool RequestProcessor::isValidRequestSize(const HttpRequest& request, const Location* /* location */, size_t config_index) const {
    // Get server config for body size limit
    const ServerConfig* server_config = getCurrentServerConfig(config_index);
    if (!server_config) {
        return true;
    }

    size_t max_body_size = server_config->getMaxBodySize();
    if (max_body_size == 0) {
        return true;
    }

    size_t request_body_size = request.getBody().length();
    return request_body_size <= max_body_size;
}