#ifndef HTTPEXCEPTION_HPP
#define HTTPEXCEPTION_HPP

#include <exception>
#include <string>

class HttpException : public std::exception {
protected:
    int _status_code;
    std::string _message;
    std::string _what_message;
    
public:
    HttpException(int status_code, const std::string& message);
    virtual ~HttpException() throw();
    
    virtual const char* what() const throw();
    int getStatusCode() const;
    const std::string& getMessage() const;
};

// Specific HTTP exception classes
class BadRequestException : public HttpException {
public:
    BadRequestException(const std::string& message = "Bad Request");
};

class UnauthorizedException : public HttpException {
public:
    UnauthorizedException(const std::string& message = "Unauthorized");
};

class ForbiddenException : public HttpException {
public:
    ForbiddenException(const std::string& message = "Forbidden");
};

class NotFoundException : public HttpException {
public:
    NotFoundException(const std::string& message = "Not Found");
};

class MethodNotAllowedException : public HttpException {
public:
    MethodNotAllowedException(const std::string& message = "Method Not Allowed");
};

class LengthRequiredException : public HttpException {
public:
    LengthRequiredException(const std::string& message = "Length Required");
};

class RequestEntityTooLargeException : public HttpException {
public:
    RequestEntityTooLargeException(const std::string& message = "Request Entity Too Large");
};

class RequestTimeoutException : public HttpException {
public:
    RequestTimeoutException(const std::string& message = "Request Timeout");
};

class InternalServerErrorException : public HttpException {
public:
    InternalServerErrorException(const std::string& message = "Internal Server Error");
};

class NotImplementedException : public HttpException {
public:
    NotImplementedException(const std::string& message = "Not Implemented");
};

class ServiceUnavailableException : public HttpException {
public:
    ServiceUnavailableException(const std::string& message = "Service Unavailable");
};

#endif