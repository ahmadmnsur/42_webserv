#include "http/CookieManager.hpp"
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <cstdio>

CookieManager::CookieManager() {
}

std::string CookieManager::urlDecode(const std::string& str) {
    std::string result;
    for (size_t i = 0; i < str.length(); ++i) {
        if (str[i] == '%' && i + 2 < str.length()) {
            int value;
            sscanf(str.substr(i + 1, 2).c_str(), "%x", &value);
            result += static_cast<char>(value);
            i += 2;
        } else if (str[i] == '+') {
            result += ' ';
        } else {
            result += str[i];
        }
    }
    return result;
}

std::string CookieManager::urlEncode(const std::string& str) {
    std::string result;
    for (size_t i = 0; i < str.length(); ++i) {
        char c = str[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~') {
            result += c;
        } else if (c == ' ') {
            result += '+';
        } else {
            char hex[4];
            sprintf(hex, "%%%02X", static_cast<unsigned char>(c));
            result += hex;
        }
    }
    return result;
}

void CookieManager::parseCookies(const std::string& cookie_header) {
    _cookies.clear();

    if (cookie_header.empty()) {
        return;
    }

    std::istringstream ss(cookie_header);
    std::string cookie_pair;

    while (std::getline(ss, cookie_pair, ';')) {
        // Trim whitespace
        size_t start = cookie_pair.find_first_not_of(" \t");
        if (start == std::string::npos) continue;

        size_t end = cookie_pair.find_last_not_of(" \t");
        cookie_pair = cookie_pair.substr(start, end - start + 1);

        size_t equal_pos = cookie_pair.find('=');
        if (equal_pos != std::string::npos) {
            std::string name = cookie_pair.substr(0, equal_pos);
            std::string value = cookie_pair.substr(equal_pos + 1);

            _cookies[name] = urlDecode(value);
        }
    }
}

std::string CookieManager::getCookie(const std::string& name) {
    std::map<std::string, std::string>::iterator it = _cookies.find(name);
    return (it != _cookies.end()) ? it->second : "";
}

std::string CookieManager::setCookie(const std::string& name, const std::string& value,
                                    int max_age, const std::string& path,
                                    const std::string& domain, bool secure,
                                    bool http_only) {
    std::ostringstream cookie_header;

    cookie_header << name << "=" << urlEncode(value);

    if (max_age > 0) {
        cookie_header << "; Max-Age=" << max_age;
    }

    if (!path.empty()) {
        cookie_header << "; Path=" << path;
    }

    if (!domain.empty()) {
        cookie_header << "; Domain=" << domain;
    }

    if (secure) {
        cookie_header << "; Secure";
    }

    if (http_only) {
        cookie_header << "; HttpOnly";
    }

    // Store in our cookies map for immediate use
    _cookies[name] = value;

    return cookie_header.str();
}

std::string CookieManager::deleteCookie(const std::string& name, const std::string& path) {
    std::ostringstream cookie_header;

    cookie_header << name << "=; Expires=Thu, 01 Jan 1970 00:00:00 GMT";

    if (!path.empty()) {
        cookie_header << "; Path=" << path;
    }

    // Remove from our cookies map
    _cookies.erase(name);

    return cookie_header.str();
}

std::map<std::string, std::string> CookieManager::getAllCookies() {
    return _cookies;
}

void CookieManager::clearCookies() {
    _cookies.clear();
}