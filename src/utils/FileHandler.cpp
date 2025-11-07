#include "FileHandler.hpp"
#include "HttpException.hpp"
#include <algorithm>
#include <sstream>
#include <iterator>
#include <vector>
#include <cstdlib>
#include <cstdio>

// FileHandle implementation
FileHandle::FileHandle(const std::string& path, std::ios::openmode mode) 
    : _ifstream(NULL), _ofstream(NULL), _path(path), _owns_stream(true) {
    if (mode & std::ios::out) {
        _ofstream = new std::ofstream(path.c_str(), mode);
    } else {
        _ifstream = new std::ifstream(path.c_str(), mode);
    }
}

FileHandle::FileHandle(const std::string& path, std::ios::openmode mode, bool create) 
    : _ifstream(NULL), _ofstream(NULL), _path(path), _owns_stream(true) {
    if (create || (mode & std::ios::out)) {
        _ofstream = new std::ofstream(path.c_str(), mode);
    } else {
        _ifstream = new std::ifstream(path.c_str(), mode);
    }
}

FileHandle::~FileHandle() {
    close();
}

bool FileHandle::isOpen() const {
    if (_ifstream) {
        return _ifstream->is_open();
    }
    if (_ofstream) {
        return _ofstream->is_open();
    }
    return false;
}

bool FileHandle::isValid() const {
    if (_ifstream) {
        return _ifstream->good();
    }
    if (_ofstream) {
        return _ofstream->good();
    }
    return false;
}

std::string FileHandle::readAll() {
    if (!_ifstream || !_ifstream->is_open()) {
        return "";
    }
    
    std::string content((std::istreambuf_iterator<char>(*_ifstream)),
                       std::istreambuf_iterator<char>());
    return content;
}

bool FileHandle::write(const std::string& content) {
    if (!_ofstream || !_ofstream->is_open()) {
        return false;
    }
    
    _ofstream->write(content.c_str(), content.length());
    return _ofstream->good();
}

void FileHandle::close() {
    if (_owns_stream) {
        if (_ifstream) {
            _ifstream->close();
            delete _ifstream;
            _ifstream = NULL;
        }
        if (_ofstream) {
            _ofstream->close();
            delete _ofstream;
            _ofstream = NULL;
        }
    }
}

// DirectoryHandle implementation
DirectoryHandle::DirectoryHandle(const std::string& path) : _dir(NULL), _path(path) {
    _dir = opendir(path.c_str());
}

DirectoryHandle::~DirectoryHandle() {
    close();
}

bool DirectoryHandle::isOpen() const {
    return _dir != NULL;
}

struct dirent* DirectoryHandle::readEntry() {
    if (!_dir) {
        return NULL;
    }
    return readdir(_dir);
}

void DirectoryHandle::rewind() {
    if (_dir) {
        rewinddir(_dir);
    }
}

void DirectoryHandle::close() {
    if (_dir) {
        closedir(_dir);
        _dir = NULL;
    }
}

// FileHandler implementation
FileHandler::FileHandler() {
}

FileHandler::~FileHandler() {
}

std::string FileHandler::readFile(const std::string& file_path) const {
    if (!fileExists(file_path) || !isRegularFile(file_path)) {
        throw NotFoundException("File not found: " + file_path);
    }
    
    FileHandle file(file_path, std::ios::binary);
    if (!file.isOpen()) {
        throw ForbiddenException("Cannot read file: " + file_path);
    }
    
    return file.readAll();
}

bool FileHandler::writeFile(const std::string& file_path, const std::string& content) const {
    FileHandle file(file_path, std::ios::binary | std::ios::out, true);
    if (!file.isOpen()) {
        return false;
    }
    
    return file.write(content);
}

bool FileHandler::deleteFile(const std::string& file_path) const {
    if (!fileExists(file_path)) {
        return false;
    }
    
    return std::remove(file_path.c_str()) == 0;
}

bool FileHandler::fileExists(const std::string& file_path) const {
    return access(file_path.c_str(), F_OK) == 0;
}

bool FileHandler::isDirectory(const std::string& path) const {
    struct stat path_stat;
    if (stat(path.c_str(), &path_stat) == 0) {
        return S_ISDIR(path_stat.st_mode);
    }
    return false;
}

bool FileHandler::isRegularFile(const std::string& path) const {
    struct stat path_stat;
    if (stat(path.c_str(), &path_stat) == 0) {
        return S_ISREG(path_stat.st_mode);
    }
    return false;
}

std::string FileHandler::generateDirectoryListing(const std::string& dir_path, 
                                                 const std::string& uri) const {
    if (!isDirectory(dir_path)) {
        throw NotFoundException("Directory not found: " + dir_path);
    }
    
    std::string body = "<html><head><title>Directory listing for " + uri + "</title></head><body>";
    body += "<h1>Directory listing for " + uri + "</h1><hr>";
    body += "<ul>";
    
    DirectoryHandle dir(dir_path);
    if (!dir.isOpen()) {
        throw ForbiddenException("Cannot access directory: " + dir_path);
    }
    
    struct dirent* entry;
    while ((entry = dir.readEntry()) != NULL) {
        std::string name = entry->d_name;
        if (name != "." && name != "..") {
            std::string href = uri;
            if (href[href.length() - 1] != '/') href += "/";
            href += name;
            body += "<li><a href=\"" + href + "\">" + name + "</a></li>";
        }
    }
    
    body += "</ul><hr></body></html>";
    return body;
}

std::string FileHandler::sanitizePath(const std::string& path) const {
    std::string sanitized = path;
    
    // Remove double slashes
    size_t pos = 0;
    while ((pos = sanitized.find("//", pos)) != std::string::npos) {
        sanitized.replace(pos, 2, "/");
    }
    
    // Handle .. and . components
    std::vector<std::string> components;
    std::istringstream iss(sanitized);
    std::string component;
    
    while (std::getline(iss, component, '/')) {
        if (component.empty() || component == ".") {
            continue;
        } else if (component == "..") {
            if (!components.empty()) {
                components.pop_back();
            }
        } else {
            components.push_back(component);
        }
    }
    
    std::string result = "/";
    for (size_t i = 0; i < components.size(); ++i) {
        if (i > 0) result += "/";
        result += components[i];
    }
    
    return result;
}

std::string FileHandler::getMimeType(const std::string& path) const {
    size_t dot_pos = path.find_last_of('.');
    if (dot_pos == std::string::npos) {
        return "application/octet-stream";
    }
    
    std::string extension = path.substr(dot_pos + 1);
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);
    
    return getMimeTypeFromExtension(extension);
}

std::string FileHandler::getMimeTypeFromExtension(const std::string& extension) const {
    if (extension == "html" || extension == "htm") return "text/html";
    if (extension == "css") return "text/css";
    if (extension == "js") return "application/javascript";
    if (extension == "json") return "application/json";
    if (extension == "xml") return "application/xml";
    if (extension == "txt") return "text/plain";
    if (extension == "jpg" || extension == "jpeg") return "image/jpeg";
    if (extension == "png") return "image/png";
    if (extension == "gif") return "image/gif";
    if (extension == "svg") return "image/svg+xml";
    if (extension == "ico") return "image/x-icon";
    if (extension == "pdf") return "application/pdf";
    if (extension == "mp4") return "video/mp4";
    if (extension == "mp3") return "audio/mpeg";
    if (extension == "wav") return "audio/wav";
    if (extension == "zip") return "application/zip";
    
    return "application/octet-stream";
}

std::string FileHandler::urlDecode(const std::string& encoded) const {
    std::string decoded;
    for (size_t i = 0; i < encoded.length(); ++i) {
        if (encoded[i] == '%' && i + 2 < encoded.length()) {
            std::string hex = encoded.substr(i + 1, 2);
            char* end;
            unsigned long value = std::strtoul(hex.c_str(), &end, 16);
            if (end == hex.c_str() + 2) {
                decoded += static_cast<char>(value);
                i += 2;
            } else {
                decoded += encoded[i];
            }
        } else if (encoded[i] == '+') {
            decoded += ' ';
        } else {
            decoded += encoded[i];
        }
    }
    return decoded;
}

bool FileHandler::isValidFilename(const std::string& filename) const {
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
    
    // Check for invalid characters (basic set)
    for (size_t i = 0; i < filename.length(); ++i) {
        char c = filename[i];
        if (c < 32 || c == '<' || c == '>' || c == ':' || c == '"' || 
            c == '|' || c == '?' || c == '*') {
            return false;
        }
    }
    
    return true;
}

bool FileHandler::isPathTraversal(const std::string& path) const {
    return path.find("..") != std::string::npos ||
           path.find("/.") != std::string::npos ||
           path[0] != '/';
}