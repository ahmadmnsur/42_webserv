#include "http/CookieApiHandler.hpp"
#include <sstream>
#include <iostream>
#include <algorithm>
#include <cstdio>

CookieApiHandler::CookieApiHandler() {
    _cookie_manager = new CookieManager();
}

CookieApiHandler::~CookieApiHandler() {
    delete _cookie_manager;
}

std::string CookieApiHandler::urlDecode(const std::string& str) {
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

std::string CookieApiHandler::urlEncode(const std::string& str) {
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

std::map<std::string, std::string> CookieApiHandler::parseFormData(const std::string& data) {
    std::map<std::string, std::string> params;
    std::istringstream iss(data);
    std::string pair;

    while (std::getline(iss, pair, '&')) {
        size_t pos = pair.find('=');
        if (pos != std::string::npos) {
            std::string key = urlDecode(pair.substr(0, pos));
            std::string value = urlDecode(pair.substr(pos + 1));
            params[key] = value;
        }
    }

    return params;
}

HttpResponse CookieApiHandler::handleSetCookie(const std::map<std::string, std::string>& params) {
    if (!params.count("name") || !params.count("value")) {
        std::string json_body = "{\"error\":\"Cookie name and value are required\"}";
        return HttpResponse::createBadRequestResponse();
    }

    std::string name = params.at("name");
    std::string value = params.at("value");

    // Parse optional parameters
    int max_age = 0;
    if (params.count("max_age")) {
        std::istringstream iss(params.at("max_age"));
        iss >> max_age;
    }

    std::string path = "/";
    if (params.count("path")) {
        path = params.at("path");
    }

    std::string domain = "";
    if (params.count("domain")) {
        domain = params.at("domain");
    }

    bool secure = false;
    if (params.count("secure") && params.at("secure") == "1") {
        secure = true;
    }

    bool http_only = false;
    if (params.count("http_only") && params.at("http_only") == "1") {
        http_only = true;
    }

    // Create response
    std::ostringstream json_response;
    json_response << "{"
                 << "\"status\":\"success\","
                 << "\"message\":\"Cookie set successfully\","
                 << "\"cookie\":{"
                 << "\"name\":\"" << name << "\","
                 << "\"value\":\"" << value << "\","
                 << "\"max_age\":" << max_age << ","
                 << "\"path\":\"" << path << "\","
                 << "\"domain\":\"" << domain << "\","
                 << "\"secure\":" << (secure ? "true" : "false") << ","
                 << "\"http_only\":" << (http_only ? "true" : "false")
                 << "}"
                 << "}";

    HttpResponse response = HttpResponse::createOkResponse(json_response.str(), "application/json");

    // Set the actual HTTP cookie
    std::string cookie_header = _cookie_manager->setCookie(name, value, max_age, path, domain, secure, http_only);
    response.setHeader("Set-Cookie", cookie_header);

    return response;
}

HttpResponse CookieApiHandler::handleGetCookies(const HttpRequest& request) {
    // Parse cookies from request
    std::string cookie_header = request.getHeader("cookie");
    _cookie_manager->parseCookies(cookie_header);

    std::map<std::string, std::string> cookies = _cookie_manager->getAllCookies();

    std::ostringstream json_response;
    json_response << "{\"cookies\":[";

    bool first = true;
    for (std::map<std::string, std::string>::const_iterator it = cookies.begin(); it != cookies.end(); ++it) {
        if (!first) json_response << ",";
        json_response << "{"
                     << "\"name\":\"" << it->first << "\","
                     << "\"value\":\"" << it->second << "\""
                     << "}";
        first = false;
    }

    json_response << "],\"count\":" << cookies.size() << "}";

    return HttpResponse::createOkResponse(json_response.str(), "application/json");
}

HttpResponse CookieApiHandler::handleDeleteCookie(const std::map<std::string, std::string>& params) {
    if (!params.count("name")) {
        std::string json_body = "{\"error\":\"Cookie name is required\"}";
        return HttpResponse::createBadRequestResponse();
    }

    std::string name = params.at("name");
    std::string path = "/";
    if (params.count("path")) {
        path = params.at("path");
    }

    // Create response
    std::ostringstream json_response;
    json_response << "{"
                 << "\"status\":\"success\","
                 << "\"message\":\"Cookie deleted successfully\","
                 << "\"cookie_name\":\"" << name << "\""
                 << "}";

    HttpResponse response = HttpResponse::createOkResponse(json_response.str(), "application/json");

    // Set the cookie deletion header
    std::string cookie_header = _cookie_manager->deleteCookie(name, path);
    response.setHeader("Set-Cookie", cookie_header);

    return response;
}

HttpResponse CookieApiHandler::handleCookieApi(const HttpRequest& request) {
    try {
        std::map<std::string, std::string> params;

        // Parse POST data or query string
        if (request.getMethod() == "POST") {
            params = parseFormData(request.getBody());
        } else if (request.getMethod() == "GET") {
            // Parse query string from URI
            std::string uri = request.getUri();
            size_t query_pos = uri.find('?');
            if (query_pos != std::string::npos) {
                params = parseFormData(uri.substr(query_pos + 1));
            }
        }

        if (!params.count("action")) {
            std::string json_body = "{\"error\":\"No action specified\"}";
            return HttpResponse::createBadRequestResponse();
        }

        std::string action = params.at("action");

        if (action == "set_cookie") {
            return handleSetCookie(params);
        } else if (action == "get_cookies") {
            return handleGetCookies(request);
        } else if (action == "delete_cookie") {
            return handleDeleteCookie(params);
        } else {
            std::ostringstream json_response;
            json_response << "{\"error\":\"Unknown action: " << action << "\"}";
            return HttpResponse::createBadRequestResponse();
        }

    } catch (const std::exception& e) {
        std::ostringstream json_response;
        json_response << "{"
                     << "\"error\":\"Internal server error\","
                     << "\"message\":\"" << e.what() << "\""
                     << "}";
        return HttpResponse::createServerErrorResponse();
    } catch (...) {
        std::string json_body = "{\"error\":\"Unknown internal server error\"}";
        return HttpResponse::createServerErrorResponse();
    }
}