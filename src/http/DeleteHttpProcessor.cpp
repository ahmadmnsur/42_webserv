#include "DeleteHttpProcessor.hpp"
#include "HttpConstants.hpp"
#include <iostream>

bool DeleteHttpProcessor::canProcess(const HttpRequest& request) const {
    return request.getMethod() == HttpConstants::METHOD_DELETE;
}

HttpResponse DeleteHttpProcessor::process(const HttpRequest& request, 
                                         const ServerConfig* /* server_config */,
                                         const Location* location) const {
    std::string uri = request.getUri();
    std::string sanitized_uri = sanitizePath(uri);
    
    if (sanitized_uri.empty()) {
        return HttpResponse::createBadRequestResponse();
    }
    
    // Handle DELETE request - delete file from upload path
    std::string upload_path = location->getUploadPath();
    if (upload_path.empty()) {
        return HttpResponse::createBadRequestResponse();
    }
    
    // Construct the full file path
    std::string file_path = upload_path;
    if (file_path[file_path.length() - 1] != '/') {
        file_path += "/";
    }
    
    // Extract filename from URI (remove leading /upload/ or similar)
    std::string filename = sanitized_uri;
    size_t last_slash = filename.find_last_of('/');
    if (last_slash != std::string::npos) {
        filename = filename.substr(last_slash + 1);
    }
    
    // URL decode the filename
    filename = urlDecode(filename);
    
    // Security check - ensure filename doesn't contain path traversal
    if (!isValidFilename(filename)) {
        return HttpResponse::createBadRequestResponse();
    }
    
    file_path += filename;
    
    // Check if file exists before attempting to delete
    if (access(file_path.c_str(), F_OK) != 0) {
        return HttpResponse::createNotFoundResponse();
    }
    
    // Attempt to delete the file using remove()
    if (std::remove(file_path.c_str()) == 0) {
        std::string response_body = "File deleted successfully: " + filename;
        return HttpResponse::createOkResponse(response_body, HttpConstants::CONTENT_TYPE_PLAIN);
    } else {
        // File exists but couldn't be deleted (permissions, etc.)
        return HttpResponse::createForbiddenResponse();
    }
}

bool DeleteHttpProcessor::isValidFilename(const std::string& filename) const {
    // Security check - ensure filename doesn't contain path traversal
    if (filename.find("..") != std::string::npos || 
        filename.find("/") != std::string::npos || 
        filename.find("\\") != std::string::npos ||
        filename.empty()) {
        return false;
    }
    
    // Additional security checks
    if (filename[0] == '.' || filename.find('\0') != std::string::npos) {
        return false;
    }
    
    return true;
}