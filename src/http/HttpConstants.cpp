#include "HttpConstants.hpp"

// HTTP Protocol
const char* const HttpConstants::HTTP_VERSION_1_0 = "HTTP/1.0";
const char* const HttpConstants::HTTP_VERSION_1_1 = "HTTP/1.1";
const char* const HttpConstants::CRLF = "\r\n";
const char* const HttpConstants::HEADER_SEPARATOR = "\r\n\r\n";

// Content Types
const char* const HttpConstants::CONTENT_TYPE_HTML = "text/html";
const char* const HttpConstants::CONTENT_TYPE_PLAIN = "text/plain";
const char* const HttpConstants::CONTENT_TYPE_JSON = "application/json";
const char* const HttpConstants::CONTENT_TYPE_OCTET_STREAM = "application/octet-stream";
const char* const HttpConstants::CONTENT_TYPE_MULTIPART_FORM = "multipart/form-data";

// HTTP Methods
const char* const HttpConstants::METHOD_GET = "GET";
const char* const HttpConstants::METHOD_POST = "POST";
const char* const HttpConstants::METHOD_DELETE = "DELETE";
const char* const HttpConstants::METHOD_HEAD = "HEAD";
const char* const HttpConstants::METHOD_PUT = "PUT";
const char* const HttpConstants::METHOD_OPTIONS = "OPTIONS";

// HTTP Headers
const char* const HttpConstants::HEADER_CONTENT_TYPE = "Content-Type";
const char* const HttpConstants::HEADER_CONTENT_LENGTH = "Content-Length";
const char* const HttpConstants::HEADER_CONNECTION = "Connection";
const char* const HttpConstants::HEADER_HOST = "Host";