#ifndef COOKIEMANAGER_HPP
#define COOKIEMANAGER_HPP

#include <string>
#include <map>
#include <vector>
#include <sstream>

class CookieManager {
public:
    struct Cookie {
        std::string name;
        std::string value;
        std::string domain;
        std::string path;
        time_t expires;
        bool secure;
        bool http_only;
        int max_age;

        Cookie() : expires(0), secure(false), http_only(false), max_age(0) {}
    };

private:
    std::map<std::string, std::string> _cookies;

    std::string urlDecode(const std::string& str);
    std::string urlEncode(const std::string& str);

public:
    CookieManager();

    // Parse cookies from HTTP_COOKIE header
    void parseCookies(const std::string& cookie_header);

    // Get a specific cookie value
    std::string getCookie(const std::string& name);

    // Set a cookie (returns Set-Cookie header value)
    std::string setCookie(const std::string& name, const std::string& value,
                         int max_age = 0, const std::string& path = "/",
                         const std::string& domain = "", bool secure = false,
                         bool http_only = true);

    // Delete a cookie (returns Set-Cookie header value)
    std::string deleteCookie(const std::string& name, const std::string& path = "/");

    // Get all cookies as a map
    std::map<std::string, std::string> getAllCookies();

    // Clear all cookies
    void clearCookies();
};

#endif