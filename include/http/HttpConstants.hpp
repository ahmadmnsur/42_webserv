#ifndef HTTPCONSTANTS_HPP
#define HTTPCONSTANTS_HPP

#include <cstddef>

class HttpConstants {
public:
    // HTTP Status Codes
    static const int STATUS_OK = 200;
    static const int STATUS_BAD_REQUEST = 400;
    static const int STATUS_UNAUTHORIZED = 401;
    static const int STATUS_FORBIDDEN = 403;
    static const int STATUS_NOT_FOUND = 404;
    static const int STATUS_METHOD_NOT_ALLOWED = 405;
    static const int STATUS_REQUEST_TIMEOUT = 408;
    static const int STATUS_LENGTH_REQUIRED = 411;
    static const int STATUS_REQUEST_ENTITY_TOO_LARGE = 413;
    static const int STATUS_INTERNAL_SERVER_ERROR = 500;
    static const int STATUS_NOT_IMPLEMENTED = 501;
    static const int STATUS_SERVICE_UNAVAILABLE = 503;
    
    // Buffer Sizes
    static const size_t BUFFER_SIZE = 65536;        // 64KB
    static const size_t CGI_BUFFER_SIZE = 4096;     // 4KB
    static const size_t MAX_FILENAME_LENGTH = 255;
    
    // Timeouts (in seconds)
    static const int EMPTY_REQUEST_TIMEOUT = 10;
    static const int INCOMPLETE_REQUEST_TIMEOUT = 10;
    static const int IMMEDIATE_TIMEOUT_TEST = 3;
    static const int POLL_TIMEOUT = 1000;  // milliseconds
    
    // HTTP Protocol
    static const char* const HTTP_VERSION_1_0;
    static const char* const HTTP_VERSION_1_1;
    static const char* const CRLF;
    static const char* const HEADER_SEPARATOR;
    
    // Content Types
    static const char* const CONTENT_TYPE_HTML;
    static const char* const CONTENT_TYPE_PLAIN;
    static const char* const CONTENT_TYPE_JSON;
    static const char* const CONTENT_TYPE_OCTET_STREAM;
    static const char* const CONTENT_TYPE_MULTIPART_FORM;
    
    // HTTP Methods
    static const char* const METHOD_GET;
    static const char* const METHOD_POST;
    static const char* const METHOD_DELETE;
    static const char* const METHOD_HEAD;
    static const char* const METHOD_PUT;
    static const char* const METHOD_OPTIONS;
    
    // HTTP Headers
    static const char* const HEADER_CONTENT_TYPE;
    static const char* const HEADER_CONTENT_LENGTH;
    static const char* const HEADER_CONNECTION;
    static const char* const HEADER_HOST;
    
private:
    HttpConstants(); // Prevent instantiation
};

#endif