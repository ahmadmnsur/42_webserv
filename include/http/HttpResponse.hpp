#ifndef HTTPRESPONSE_HPP
#define HTTPRESPONSE_HPP

#include <string>
#include <map>
#include <sstream>
#include <vector>

class HttpResponse {
private:
    int _status_code;
    std::string _status_message;
    std::string _version;
    std::map<std::string, std::string> _headers;
    std::vector<std::string> _set_cookies;
    std::string _body;
    bool _is_head_response;
   
    std::string getStatusMessage(int status_code) const;

public:
    
    HttpResponse();
    
    ~HttpResponse();
   
    void setStatusCode(int status_code);
   
    void setVersion(const std::string& version);
   
    void setHeader(const std::string& name, const std::string& value);
   
    void setBody(const std::string& body);
  
    void setContentType(const std::string& content_type);

    void setContentLength(size_t length);

    void setConnection(bool keep_alive);
 
    int getStatusCode() const;

    const std::string& getVersion() const;

    const std::string& getBody() const;
 
    std::string getHeader(const std::string& name) const;
    
    std::string toString() const;
    
    static HttpResponse createOkResponse(const std::string& body, const std::string& content_type = "text/plain");
 
    static HttpResponse createHeadResponse(const std::string& content_type = "text/plain", size_t content_length = 0);

    static HttpResponse createNotFoundResponse();

    static HttpResponse createForbiddenResponse();

    static HttpResponse createServerErrorResponse();

    static HttpResponse createBadRequestResponse();

    static HttpResponse createMethodNotAllowedResponse();

    static HttpResponse createMethodNotAllowedResponse(const std::vector<std::string>& allowed_methods);

    static HttpResponse createLengthRequiredResponse();

    static HttpResponse createRequestTimeoutResponse();

    static HttpResponse createRequestEntityTooLargeResponse();

    static HttpResponse createRedirectResponse(const std::string& redirect_info);

    void clear();

	void setCookie(const std::string& name, const std::string& value, 
	               int max_age = 0, const std::string& path = "/", 
    	           bool secure = false, bool http_only = true);

	void deleteCookie(const std::string& name, const std::string& path = "/");

	void clearCookies();

	void setCookieFromString(const std::string& cookie_string);
};

#endif