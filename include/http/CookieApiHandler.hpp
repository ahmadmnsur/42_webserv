#ifndef COOKIEAPIHANDLER_HPP
#define COOKIEAPIHANDLER_HPP

#include <string>
#include <map>
#include <vector>
#include <sstream>
#include "http/HttpRequest.hpp"
#include "http/HttpResponse.hpp"
#include "http/CookieManager.hpp"

class CookieApiHandler {
private:
    CookieManager* _cookie_manager;

    std::string urlDecode(const std::string& str);
    std::string urlEncode(const std::string& str);
    std::map<std::string, std::string> parseFormData(const std::string& data);

    // Cookie operation handlers
    HttpResponse handleSetCookie(const std::map<std::string, std::string>& params);
    HttpResponse handleGetCookies(const HttpRequest& request);
    HttpResponse handleDeleteCookie(const std::map<std::string, std::string>& params);

public:
    CookieApiHandler();
    ~CookieApiHandler();

    // Main cookie API handler
    HttpResponse handleCookieApi(const HttpRequest& request);
};

#endif