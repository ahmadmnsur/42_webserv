#include "HttpException.hpp"
#include <sstream>

HttpException::HttpException(int status_code, const std::string& message) 
    : _status_code(status_code), _message(message) {
    std::ostringstream oss;
    oss << "HTTP " << _status_code << ": " << _message;
    _what_message = oss.str();
}

HttpException::~HttpException() throw() {
}

const char* HttpException::what() const throw() {
    return _what_message.c_str();
}

int HttpException::getStatusCode() const {
    return _status_code;
}

const std::string& HttpException::getMessage() const {
    return _message;
}

// Specific exception implementations
BadRequestException::BadRequestException(const std::string& message) 
    : HttpException(400, message) {
}

UnauthorizedException::UnauthorizedException(const std::string& message) 
    : HttpException(401, message) {
}

ForbiddenException::ForbiddenException(const std::string& message) 
    : HttpException(403, message) {
}

NotFoundException::NotFoundException(const std::string& message) 
    : HttpException(404, message) {
}

MethodNotAllowedException::MethodNotAllowedException(const std::string& message) 
    : HttpException(405, message) {
}

LengthRequiredException::LengthRequiredException(const std::string& message) 
    : HttpException(411, message) {
}

RequestEntityTooLargeException::RequestEntityTooLargeException(const std::string& message) 
    : HttpException(413, message) {
}

RequestTimeoutException::RequestTimeoutException(const std::string& message) 
    : HttpException(408, message) {
}

InternalServerErrorException::InternalServerErrorException(const std::string& message) 
    : HttpException(500, message) {
}

NotImplementedException::NotImplementedException(const std::string& message) 
    : HttpException(501, message) {
}

ServiceUnavailableException::ServiceUnavailableException(const std::string& message) 
    : HttpException(503, message) {
}