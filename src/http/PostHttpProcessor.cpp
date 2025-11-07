#include "PostHttpProcessor.hpp"
#include "HttpConstants.hpp"
#include <unistd.h>
#include <iostream>
#include <sstream>
#include <fstream>
#include <cstdlib>

bool PostHttpProcessor::canProcess(const HttpRequest& request) const {
    return request.getMethod() == HttpConstants::METHOD_POST;
}

HttpResponse PostHttpProcessor::process(const HttpRequest& request, 
                                       const ServerConfig* /* server_config */,
                                       const Location* location) const {
    std::string uri = request.getUri();
    std::string sanitized_uri = sanitizePath(uri);
    
    if (sanitized_uri.empty()) {
        return HttpResponse::createBadRequestResponse();
    }
    
    // Check if this is a CGI request
    std::string interpreter_path;
    if (isCgiScript(sanitized_uri, location, interpreter_path)) {
        std::string file_path = location->getRoot();
        if (file_path.empty() || file_path[file_path.length() - 1] != '/') {
            file_path += "/";
        }
        file_path += sanitized_uri;
        
        if (access(file_path.c_str(), F_OK) == 0) {
            return executeCgiScript(request, file_path, interpreter_path);
        } else {
            return HttpResponse::createNotFoundResponse();
        }
    }
    
    std::string upload_path = location->getUploadPath();
    if (!upload_path.empty()) {
        return handleFileUpload(request, location, sanitized_uri);
    }
    
    std::string body = "POST request received\nURI: " + sanitized_uri + "\nBody: " + request.getBody();
    return HttpResponse::createOkResponse(body, HttpConstants::CONTENT_TYPE_PLAIN);
}

HttpResponse PostHttpProcessor::handleFileUpload(const HttpRequest& request,
                                                const Location* location,
                                                const std::string& /* uri */) const {
    std::string upload_path = location->getUploadPath();
    if (upload_path.empty()) {
        return HttpResponse::createServerErrorResponse();
    }
    
    std::string body = request.getBody();
    if (body.empty()) {
        return HttpResponse::createBadRequestResponse();
    }
    
    std::string filename;
    std::string file_content;
    
    // Check if this is multipart/form-data
    std::string content_type = request.getHeader(HttpConstants::HEADER_CONTENT_TYPE);
    if (content_type.find(HttpConstants::CONTENT_TYPE_MULTIPART_FORM) != std::string::npos) {
        file_content = parseMultipartUpload(body, content_type, filename);
        if (filename.empty() || file_content.empty()) {
            return HttpResponse::createBadRequestResponse();
        }
    } else {
        // Simple POST data - use timestamp as filename
        std::ostringstream filename_stream;
        filename_stream << "upload_" << time(NULL) << ".txt";
        filename = filename_stream.str();
        file_content = body;
    }
    
    // Security check - ensure filename doesn't contain path traversal
    if (filename.find("..") != std::string::npos || 
        filename.find("/") != std::string::npos || 
        filename.find("\\") != std::string::npos ||
        filename.empty()) {
        return HttpResponse::createBadRequestResponse();
    }
    
    // Write file
    std::string full_path = upload_path;
    if (full_path[full_path.length() - 1] != '/') {
        full_path += "/";
    }
    full_path += filename;
    
    std::ofstream file(full_path.c_str(), std::ios::binary);
    if (!file.is_open()) {
        return HttpResponse::createServerErrorResponse();
    }
    
    file.write(file_content.c_str(), file_content.length());
    file.close();
    
    std::string response_body = "File uploaded successfully: " + filename;
    return HttpResponse::createOkResponse(response_body, HttpConstants::CONTENT_TYPE_PLAIN);
}

std::string PostHttpProcessor::parseMultipartUpload(const std::string& body, 
                                                   const std::string& content_type,
                                                   std::string& filename) const {
    // Extract boundary from Content-Type header
    size_t boundary_pos = content_type.find("boundary=");
    if (boundary_pos == std::string::npos) {
        return "";
    }
    
    std::string boundary = "--" + content_type.substr(boundary_pos + 9);
    
    // Simple multipart parsing - find file data
    size_t start_pos = body.find(boundary);
    if (start_pos == std::string::npos) {
        return "";
    }
    
    // Find the file content between boundaries
    size_t content_start = body.find(HttpConstants::HEADER_SEPARATOR, start_pos);
    if (content_start == std::string::npos) {
        content_start = body.find("\n\n", start_pos);
        if (content_start == std::string::npos) {
            return "";
        }
        content_start += 2;
    } else {
        content_start += 4;
    }
    
    // Find next boundary
    size_t content_end = body.find(boundary, content_start);
    if (content_end == std::string::npos) {
        return "";
    }
    
    // Extract filename from Content-Disposition header
    size_t filename_pos = body.find("filename=\"", start_pos);
    if (filename_pos != std::string::npos && filename_pos < content_start) {
        filename_pos += 10; // length of "filename=\""
        size_t filename_end = body.find("\"", filename_pos);
        if (filename_end != std::string::npos) {
            filename = body.substr(filename_pos, filename_end - filename_pos);
        }
    }
    
    if (filename.empty()) {
        std::ostringstream filename_stream;
        filename_stream << "upload_" << time(NULL) << ".bin";
        filename = filename_stream.str();
    }
    
    // Extract file content
    std::string file_content = body.substr(content_start, content_end - content_start - 2); // -2 for \r\n before boundary
    
    return file_content;
}