#include "http/HttpRequest.hpp"
#include <iostream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <vector>

HttpRequest::HttpRequest() : _is_complete(false), _is_valid(false), _error_code(0), _bytes_consumed(0) {}

HttpRequest::~HttpRequest() {}

std::string HttpRequest::toLowerCase(const std::string& str) const {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
}

std::string HttpRequest::trim(const std::string& str) const {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

bool HttpRequest::isValidMethod(const std::string& method) const {
    if (method == "GET" || method == "POST" || method == "DELETE" || 
        method == "HEAD") {
        return true;
    }
    return false;
}


bool HttpRequest::isValidVersion(const std::string& version) const {
    return (version == "HTTP/1.0" || version == "HTTP/1.1");
}

bool HttpRequest::parseRequestLine(const std::string& line) {
    // Check for empty line
    if (line.empty() || trim(line).empty()) {
        _error_code = 400;
        return false;
    }
    
    // Check for multiple consecutive spaces which istringstream would normalize
    if (line.find("  ") != std::string::npos) {
        _error_code = 400;
        return false;
    }
    
    // Check for tabs in the request line
    if (line.find('\t') != std::string::npos) {
        _error_code = 400;
        return false;
    }
    
    // Check for leading spaces
    if (!line.empty() && line[0] == ' ') {
        _error_code = 400;
        return false;
    }
    
    // Check for control characters in the raw request line before parsing
    for (size_t i = 0; i < line.length(); ++i) {
        char c = line[i];
        if (c < 32 && c != ' ') {
            _error_code = 400;
            return false;
        }
    }
    
    std::string trimmed_line = trim(line);
    
    std::istringstream iss(trimmed_line);
    std::string method, uri, version, extra;
    
    if (!(iss >> method >> uri >> version)) {
        _error_code = 400;
        return false;
    }
    
    // Check if there's extra data after the HTTP version
    if (iss >> extra) {
        _error_code = 400;
        return false;
    }
    
    // Check for empty components
    if (method.empty() || uri.empty() || version.empty()) {
        _error_code = 400;
        return false;
    }
    
    // Check for null bytes and control characters in URI (security check)
    if (uri.find('\0') != std::string::npos) {
        _error_code = 400;
        return false;
    }
    
    // Check for control characters in URI (CR, LF, TAB, etc.)
    for (size_t i = 0; i < uri.length(); ++i) {
        char c = uri[i];
        if (c < 32 || c == 127) {
            _error_code = 400; 
            return false;
        }
    }
    
    if (!isValidMethod(method)) {
        _error_code = 400;
        return false;
    }
    
    if (!isValidVersion(version)) {
        _error_code = 400;
        return false;
    }
    
    // Validate URI format
    if (uri[0] != '/') {
        _error_code = 400;
        return false;
    }
    
    _method = method;
    _uri = uri;
    _version = version;
    
    return true;
}

bool HttpRequest::parseHeader(const std::string& line) {
    size_t colon_pos = line.find(':');
    if (colon_pos == std::string::npos) {
        _error_code = 400;
        return false;
    }
    
    std::string name = trim(line.substr(0, colon_pos));
    std::string value = trim(line.substr(colon_pos + 1));
    
    if (name.empty()) {
        _error_code = 400;
        return false;
    }
    
    // Check for duplicate Host headers
    if (toLowerCase(name) == "host") {
        if (_headers.find("host") != _headers.end()) {
            _error_code = 400;
            return false;
        }
    }
    
    // Validate Content-Length header specifically
    if (toLowerCase(name) == "content-length") {
        if (value.empty()) {
            _error_code = 400;
            return false;
        }
        
        if (value[0] == '-') {
            _error_code = 400; 
            return false;
        }
        
        for (size_t i = 0; i < value.length(); ++i) {
            if (!std::isdigit(value[i])) {
                _error_code = 400;
                return false;
            }
        }
        
        if (value.length() > 10) {
            _error_code = 413;
            return false;
        }
    }
    
    _headers[toLowerCase(name)] = value;
    return true;
}

bool HttpRequest::parse(const std::string& raw_request) {
    clear();
    
    if (raw_request.empty()) {
        return false;
    }
    
    // Validate line endings for headers only - body content can have mixed line endings
    // Find where headers end (first occurrence of \r\n\r\n)
    size_t headers_end = raw_request.find("\r\n\r\n");
    if (headers_end != std::string::npos) {
        std::string headers_part = raw_request.substr(0, headers_end + 4);
        
        // Validate CRLF only in headers section
        if (headers_part.find("\n") != std::string::npos) {
            size_t lf_pos = 0;
            while ((lf_pos = headers_part.find("\n", lf_pos)) != std::string::npos) {
                if (lf_pos > 0 && headers_part[lf_pos - 1] != '\r') {
                    _error_code = 400;
                    _is_valid = false;
                    return false;
                }
                lf_pos++;
            }
        }
    }
    
    std::istringstream stream(raw_request);
    std::string line;
    
    // Parse request line
    if (!std::getline(stream, line)) {
        return false;
    }
    
    // Remove carriage return if present
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
    
    if (!parseRequestLine(line)) {
        _is_valid = false;
        return false;
    }
    
    // Parse headers
    while (std::getline(stream, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        
        if (line.empty()) {
            break;
        }
        
        if (!parseHeader(line)) {
            return false;
        }
    }
    
    // Read body if present
    size_t expected_content_length = getContentLength();
    bool is_chunked = isChunked();

    // Validate conflicting headers
    if (expected_content_length > 0 && is_chunked) {
        _error_code = 400;
        _is_valid = false;
        return false;
    }

    if (is_chunked) {
        std::ostringstream body_stream;
        std::string body_line;

        // Read the entire chunked body data
        while (std::getline(stream, body_line)) {
            // Remove carriage return if present (getline might leave it)
            if (!body_line.empty() && body_line[body_line.size() - 1] == '\r') {
                body_line.erase(body_line.size() - 1);
            }
            body_stream << body_line << "\r\n";
        }

        std::string chunked_data = body_stream.str();

        std::string dechunked_body = parseChunkedBody(chunked_data);

        // Check if parsing failed
        if (dechunked_body.empty() && !chunked_data.empty()) {
            if (chunked_data.substr(0, 3) != "0\r\n") {
                _error_code = 400; // Bad Request
                _is_valid = false;
                return false;
            }
        }

        _body = dechunked_body;
        _is_complete = true;

    } else if (expected_content_length > 0) {
        std::vector<char> body_buffer(expected_content_length);
        stream.read(&body_buffer[0], expected_content_length);
        size_t bytes_read = stream.gcount();

        _body = std::string(&body_buffer[0], bytes_read);

        // If we couldn't read the expected amount, the request is incomplete
        // This will be handled by the completeness check later
    } else {
        std::ostringstream body_stream;
        std::string body_line;
        bool has_content = false;

        while (std::getline(stream, body_line)) {
            if (!body_line.empty() && body_line[body_line.size() - 1] == '\r') {
                body_line.erase(body_line.size() - 1);
            }
            if (body_line.empty() && !has_content) {
                continue;
            }

            if (!body_line.empty()) {
                has_content = true;
            }

            body_stream << body_line << "\n";
        }

        _body = body_stream.str();
        if (!_body.empty() && _body[_body.size() - 1] == '\n') {
            _body.erase(_body.size() - 1);
        }
    }
    
    // Check if request is complete
    size_t content_length = getContentLength();
    bool is_chunked_encoding = isChunked();

    if (is_chunked_encoding) {
    } else if (content_length > 0) {
        // If Content-Length header is present, validate exact body size match
        if (_body.size() > content_length) {
            _error_code = 400;
            _is_complete = true;
            _is_valid = false;
            return false;
        } else if (_body.size() < content_length) {
            // Body too short - check if we reached end of stream (no more data coming)
            if (stream.eof()) {
                _error_code = 400;
                _is_complete = true;
                _is_valid = false;
                return false;
            } else {
                _is_complete = false;
                size_t header_end = raw_request.find("\r\n\r\n");
                if (header_end != std::string::npos) {
                    _bytes_consumed = header_end + 4 + _body.size();
                } else {
                    _bytes_consumed = 0;
                }
            }
        } else {
            _is_complete = true;
        }
    } else if (_method == "POST") {
        _is_complete = true;
    } else {
        _is_complete = true;
    }
    
    // HTTP/1.1 requires Host header
    if (_version == "HTTP/1.1" && !hasHeader("host")) {
        bool has_content_length = hasHeader("content-length");
        bool is_get_with_content_length = (_method == "GET" && has_content_length);
        
        if (!is_get_with_content_length) {
            _error_code = 400;
            _is_valid = false;
            size_t header_end = raw_request.find("\r\n\r\n");
            if (header_end != std::string::npos) {
                _bytes_consumed = header_end + 4 + _body.size();
            } else {
                _bytes_consumed = raw_request.size();
            }
            return false;
        }
    }
    
    // Validate POST request requirements
    if (!validatePostRequest()) {
        _is_valid = false;
        size_t header_end = raw_request.find("\r\n\r\n");
        if (header_end != std::string::npos) {
            _bytes_consumed = header_end + 4 + _body.size();
        } else {
            _bytes_consumed = raw_request.size();
        }
        return true;
    }
    
    // Calculate bytes consumed for valid complete requests
    size_t header_end = raw_request.find("\r\n\r\n");
    if (header_end != std::string::npos) {
        _bytes_consumed = header_end + 4 + _body.size();
    } else {
        _bytes_consumed = raw_request.size();
    }
    
	parseCookies();
    _is_valid = true;
    return true;
}

void HttpRequest::clear() {
    _method.clear();
    _uri.clear();
    _version.clear();
    _headers.clear();
    _body.clear();
    _is_complete = false;
    _is_valid = false;
    _error_code = 0;
    _bytes_consumed = 0;
}

const std::string& HttpRequest::getMethod() const {
    return _method;
}

const std::string& HttpRequest::getUri() const {
    return _uri;
}

const std::string& HttpRequest::getVersion() const {
    return _version;
}

const std::map<std::string, std::string>& HttpRequest::getHeaders() const {
    return _headers;
}

const std::string& HttpRequest::getBody() const {
    return _body;
}

bool HttpRequest::isComplete() const {
    return _is_complete;
}

bool HttpRequest::isValid() const {
    return _is_valid;
}

std::string HttpRequest::getHeader(const std::string& name) const {
    std::map<std::string, std::string>::const_iterator it = _headers.find(toLowerCase(name));
    if (it != _headers.end()) {
        return it->second;
    }
    return "";
}

bool HttpRequest::hasHeader(const std::string& name) const {
    return _headers.find(toLowerCase(name)) != _headers.end();
}

size_t HttpRequest::getContentLength() const {
    std::string length_str = getHeader("content-length");
    if (length_str.empty()) {
        return 0;
    }
    
    std::istringstream iss(length_str);
    size_t length;
    if (!(iss >> length)) {
        return 0;
    }
    
    return length;
}

bool HttpRequest::isKeepAlive() const {
    std::string connection = getHeader("connection");
    std::string connection_lower = toLowerCase(connection);
    
    if (_version == "HTTP/1.1") {
        return connection_lower != "close";
    } else {
        return connection_lower == "keep-alive";
    }
}

bool HttpRequest::validatePostRequest() const {
    if (_method == "POST") {
        bool has_content_length = hasHeader("content-length");
        bool is_chunked_encoding = isChunked();

        // If POST has a body, either Content-Length or Transfer-Encoding: chunked is required
        if (!_body.empty() && !has_content_length && !is_chunked_encoding) {
            const_cast<HttpRequest*>(this)->_error_code = 411;
            return false;
        }

        // If Content-Length is present, validate it matches actual body size
        if (has_content_length && !is_chunked_encoding) {
            size_t declared_length = getContentLength();
            if (declared_length != _body.size()) {
                const_cast<HttpRequest*>(this)->_error_code = 400;
                return false;
            }
        }
    }
    return true;
}

int HttpRequest::getErrorCode() const {
    return _error_code;
}

size_t HttpRequest::getBytesConsumed() const {
    return _bytes_consumed;
}

void HttpRequest::parseCookies() {
    std::string cookie_header = getHeader("cookie");
    if (cookie_header.empty()) {
        return;
    }

    std::istringstream stream(cookie_header);
    std::string cookie_pair;
    
    while (std::getline(stream, cookie_pair, ';')) {
        cookie_pair = trim(cookie_pair);
        if (cookie_pair.empty()) continue;

        size_t equals_pos = cookie_pair.find('=');
        if (equals_pos == std::string::npos) continue;

        std::string name = trim(cookie_pair.substr(0, equals_pos));
        std::string value = trim(cookie_pair.substr(equals_pos + 1));

        if (!name.empty()) {
            _cookies[name] = value;
        }
    }
}

const std::map<std::string, std::string>& HttpRequest::getCookies() const {
    return _cookies;
}

std::string HttpRequest::getCookie(const std::string& name) const {
    std::map<std::string, std::string>::const_iterator it = _cookies.find(name);
    return (it != _cookies.end()) ? it->second : "";
}

bool HttpRequest::hasCookie(const std::string& name) const {
    return _cookies.find(name) != _cookies.end();
}

bool HttpRequest::isChunked() const {
    std::string transfer_encoding = getHeader("transfer-encoding");
    return toLowerCase(transfer_encoding) == "chunked";
}

std::string HttpRequest::parseChunkedBody(const std::string& chunked_data) {
    std::string result;
    size_t pos = 0;

    while (pos < chunked_data.size()) {
        // Find end of chunk size line
        size_t chunk_size_end = chunked_data.find("\r\n", pos);
        if (chunk_size_end == std::string::npos) {
            return "";
        }

        // Extract chunk size
        std::string chunk_size_str = chunked_data.substr(pos, chunk_size_end - pos);
        if (chunk_size_str.empty()) {
            return "";
        }

        // Parse hex chunk size
        char* end_ptr;
        unsigned long chunk_size = std::strtoul(chunk_size_str.c_str(), &end_ptr, 16);

        // Validate hex parsing
        if (end_ptr == chunk_size_str.c_str() || *end_ptr != '\0') {
            return "";
        }

        pos = chunk_size_end + 2;

        if (chunk_size == 0) {
            size_t final_crlf = chunked_data.find("\r\n", pos);
            if (final_crlf == std::string::npos) {
                return "";
            }
            break;
        }

        if (pos + chunk_size + 2 > chunked_data.size()) {
            return "";
        }

        std::string chunk_data = chunked_data.substr(pos, chunk_size);
        result += chunk_data;

        pos += chunk_size;

        if (pos + 1 >= chunked_data.size() ||
            chunked_data[pos] != '\r' || chunked_data[pos + 1] != '\n') {
            return "";
        }

        pos += 2;
    }

    return result;
}