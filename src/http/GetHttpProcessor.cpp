#include "GetHttpProcessor.hpp"
#include "HttpConstants.hpp"
#include <fstream>
#include <sstream>
#include <unistd.h>
#include <iostream>

bool GetHttpProcessor::canProcess(const HttpRequest& request) const {
    const std::string& method = request.getMethod();
    return method == HttpConstants::METHOD_GET || method == HttpConstants::METHOD_HEAD;
}

HttpResponse GetHttpProcessor::process(const HttpRequest& request, 
                                      const ServerConfig* /* server_config */,
                                      const Location* location) const {
    std::string uri = request.getUri();
    std::string sanitized_uri = sanitizePath(uri);
    
    if (sanitized_uri.empty()) {
        return HttpResponse::createBadRequestResponse();
    }
    
    // Construct the full file path
    std::string file_path = location->getRoot();
    if (file_path.empty() || file_path[file_path.length() - 1] != '/') {
        file_path += "/";
    }
    file_path += sanitized_uri;
    
    // Check if the path exists
    struct stat path_stat;
    if (stat(file_path.c_str(), &path_stat) == 0) {
        if (S_ISDIR(path_stat.st_mode)) {
            return serveDirectory(file_path, sanitized_uri, location);
        } else {
            // Check if it's a CGI script first
            std::string interpreter_path;
            if (isCgiScript(sanitized_uri, location, interpreter_path)) {
                return executeCgiScript(request, file_path, interpreter_path);
            } else {
                return serveFile(file_path);
            }
        }
    } else {
        return HttpResponse::createNotFoundResponse();
    }
}

HttpResponse GetHttpProcessor::serveFile(const std::string& file_path) const {
    std::ifstream file(file_path.c_str(), std::ios::binary);
    if (!file.is_open()) {
        return HttpResponse::createForbiddenResponse();
    }
    
    std::string file_content((std::istreambuf_iterator<char>(file)),
                            std::istreambuf_iterator<char>());
    file.close();
    
    std::string detected_mime = getMimeType(file_path);
    return HttpResponse::createOkResponse(file_content, detected_mime);
}

HttpResponse GetHttpProcessor::serveDirectory(const std::string& dir_path, 
                                             const std::string& uri,
                                             const Location* location) const {
    std::string index_file_path = dir_path;
    if (index_file_path[index_file_path.length() - 1] != '/') {
        index_file_path += "/";
    }
    
    // Check for index files
    const std::vector<std::string>& index_files = location->getIndexFiles();
    for (std::vector<std::string>::const_iterator it = index_files.begin(); 
         it != index_files.end(); ++it) {
        std::string index_path = index_file_path + *it;
        if (access(index_path.c_str(), F_OK) == 0) {
            return serveFile(index_path);
        }
    }
    
    // No index file found - check if autoindex is enabled
    if (location->getAutoindex()) {
        std::string body = generateDirectoryListing(dir_path, uri);
        return HttpResponse::createOkResponse(body, HttpConstants::CONTENT_TYPE_HTML);
    } else {
        return HttpResponse::createForbiddenResponse();
    }
}

std::string GetHttpProcessor::generateDirectoryListing(const std::string& dir_path, 
                                                      const std::string& uri) const {
    std::string body = "<html><head><title>Directory listing for " + uri + "</title></head><body>";
    body += "<h1>Directory listing for " + uri + "</h1><hr>";
    body += "<ul>";
    
    DIR* dir = opendir(dir_path.c_str());
    if (dir) {
        struct dirent* entry;
        while ((entry = readdir(dir)) != NULL) {
            std::string name = entry->d_name;
            if (name != "." && name != "..") {
                std::string href = uri;
                if (href[href.length() - 1] != '/') href += "/";
                href += name;
                body += "<li><a href=\"" + href + "\">" + name + "</a></li>";
            }
        }
        closedir(dir);
    }
    
    body += "</ul><hr></body></html>";
    return body;
}