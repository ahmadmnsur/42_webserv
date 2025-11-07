#include "http/SessionApiHandler.hpp"
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <cstdio>
#include <algorithm>

SessionApiHandler::SessionApiHandler() {
    _session_manager = SessionManager::getInstance();
    _cookie_manager = new CookieManager();
}

SessionApiHandler::~SessionApiHandler() {
    delete _cookie_manager;
}

std::string SessionApiHandler::urlDecode(const std::string& str) {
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

std::string SessionApiHandler::urlEncode(const std::string& str) {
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

std::map<std::string, std::string> SessionApiHandler::parseFormData(const std::string& data) {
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

std::string SessionApiHandler::getCurrentSessionId(const HttpRequest& request) {
    std::string cookie_header = request.getHeader("cookie");
    if (cookie_header.empty()) {
        return "";
    }

    _cookie_manager->parseCookies(cookie_header);
    return _cookie_manager->getCookie("WEBSERV_SESSION_ID");
}

std::string SessionApiHandler::createJsonResponse(const std::string& json_body, int status_code) {
    std::ostringstream oss;
    oss << "HTTP/1.1 " << status_code << " OK\r\n";
    oss << "Content-Type: application/json\r\n";
    oss << "Content-Length: " << json_body.length() << "\r\n";
    oss << "\r\n";
    oss << json_body;
    return oss.str();
}

HttpResponse SessionApiHandler::handleCreateSession(const std::map<std::string, std::string>& params) {
    std::string new_session_id = _session_manager->createSession();
    std::string initial_data = params.count("initial_data") ? params.at("initial_data") : "";

    // Parse initial data - try JSON first, then fallback to form data
    if (!initial_data.empty()) {
        // Check if it looks like JSON (starts with { and ends with })
        if (initial_data[0] == '{' && initial_data[initial_data.length() - 1] == '}') {
            // Simple JSON parsing for key-value pairs
            // Remove outer braces and split by commas
            std::string json_content = initial_data.substr(1, initial_data.length() - 2);
            std::istringstream json_stream(json_content);
            std::string pair;

            while (std::getline(json_stream, pair, ',')) {
                // Remove quotes and split by colon
                size_t colon_pos = pair.find(':');
                if (colon_pos != std::string::npos) {
                    std::string key = pair.substr(0, colon_pos);
                    std::string value = pair.substr(colon_pos + 1);

                    // Remove quotes from key and value
                    if (key.length() >= 2 && key[0] == '"' && key[key.length() - 1] == '"') {
                        key = key.substr(1, key.length() - 2);
                    }
                    if (value.length() >= 2 && value[0] == '"' && value[value.length() - 1] == '"') {
                        value = value.substr(1, value.length() - 2);
                    }

                    _session_manager->setSessionData(new_session_id, key, value);
                }
            }
        } else {
            // Parse as form data
            std::map<std::string, std::string> data_params = parseFormData(initial_data);
            for (std::map<std::string, std::string>::const_iterator it = data_params.begin(); it != data_params.end(); ++it) {
                _session_manager->setSessionData(new_session_id, it->first, it->second);
            }
        }
    }

    SessionManager::Session* session = _session_manager->getSession(new_session_id);
    if (session) {
        std::ostringstream json_response;
        json_response << "{"
                     << "\"session_id\":\"" << new_session_id << "\","
                     << "\"status\":\"created\","
                     << "\"created_at\":" << session->created_at << ","
                     << "\"last_accessed\":" << session->last_accessed
                     << "}";

        HttpResponse response = HttpResponse::createOkResponse(json_response.str(), "application/json");
        response.setCookie("WEBSERV_SESSION_ID", new_session_id, 1800, "/", false, true);
        return response;
    } else {
        return HttpResponse::createServerErrorResponse();
    }
}

HttpResponse SessionApiHandler::handleGetSessionInfo(const std::map<std::string, std::string>& /* params */, const HttpRequest& request) {
    std::string current_session_id = getCurrentSessionId(request);

    if (!current_session_id.empty()) {
        SessionManager::Session* session = _session_manager->getSession(current_session_id);
        if (session) {
            std::ostringstream json_response;
            json_response << "{"
                         << "\"session_id\":\"" << current_session_id << "\","
                         << "\"status\":\"active\","
                         << "\"created_at\":" << session->created_at << ","
                         << "\"last_accessed\":" << session->last_accessed
                         << "}";
            return HttpResponse::createOkResponse(json_response.str(), "application/json");
        } else {
            return HttpResponse::createOkResponse("{\"session_id\":null,\"status\":\"inactive\"}", "application/json");
        }
    } else {
        return HttpResponse::createOkResponse("{\"session_id\":null,\"status\":\"inactive\"}", "application/json");
    }
}

HttpResponse SessionApiHandler::handleMonitorSessionInfo(const std::map<std::string, std::string>& /* params */, const HttpRequest& request) {
    std::string current_session_id = getCurrentSessionId(request);

    if (!current_session_id.empty()) {
        SessionManager::Session* session = _session_manager->getSession(current_session_id);
        if (session) {
            std::ostringstream json_response;
            json_response << "{"
                         << "\"session_id\":\"" << current_session_id << "\","
                         << "\"status\":\"active\","
                         << "\"created_at\":" << session->created_at << ","
                         << "\"last_accessed\":" << session->last_accessed
                         << "}";
            return HttpResponse::createOkResponse(json_response.str(), "application/json");
        } else {
            return HttpResponse::createOkResponse("{\"session_id\":null,\"status\":\"inactive\"}", "application/json");
        }
    } else {
        return HttpResponse::createOkResponse("{\"session_id\":null,\"status\":\"inactive\"}", "application/json");
    }
}

HttpResponse SessionApiHandler::handleDestroySession(const std::map<std::string, std::string>& /* params */, const HttpRequest& request) {
    std::string current_session_id = getCurrentSessionId(request);

    if (!current_session_id.empty()) {
        _session_manager->destroySession(current_session_id);

        std::ostringstream json_response;
        json_response << "{"
                     << "\"status\":\"destroyed\","
                     << "\"session_id\":\"" << current_session_id << "\""
                     << "}";

        HttpResponse response = HttpResponse::createOkResponse(json_response.str(), "application/json");
        response.deleteCookie("WEBSERV_SESSION_ID", "/");
        return response;
    } else {
        return HttpResponse::createNotFoundResponse();
    }
}

HttpResponse SessionApiHandler::handleSetData(const std::map<std::string, std::string>& params, const HttpRequest& request) {
    std::string current_session_id = getCurrentSessionId(request);

    if (current_session_id.empty()) {
        std::string json_body = "{\"error\":\"No active session\"}";
        HttpResponse response = HttpResponse::createNotFoundResponse();
        response.setStatusCode(401);
        response.setBody(json_body);
        response.setContentType("application/json");
        return response;
    }

    if (!params.count("key")) {
        std::string json_body = "{\"error\":\"Key is required\"}";
        HttpResponse response = HttpResponse::createBadRequestResponse();
        response.setBody(json_body);
        response.setContentType("application/json");
        return response;
    }

    std::string key = params.at("key");
    std::string value = params.count("value") ? params.at("value") : "";

    if (_session_manager->setSessionData(current_session_id, key, value)) {
        std::ostringstream json_response;
        json_response << "{"
                     << "\"status\":\"success\","
                     << "\"session_id\":\"" << current_session_id << "\","
                     << "\"key\":\"" << key << "\","
                     << "\"value\":\"" << value << "\","
                     << "\"timestamp\":" << time(NULL)
                     << "}";
        return HttpResponse::createOkResponse(json_response.str(), "application/json");
    } else {
        return HttpResponse::createServerErrorResponse();
    }
}

HttpResponse SessionApiHandler::handleGetData(const std::map<std::string, std::string>& params, const HttpRequest& request) {
    std::string current_session_id = getCurrentSessionId(request);

    if (current_session_id.empty()) {
        std::string json_body = "{\"error\":\"No active session\"}";
        HttpResponse response = HttpResponse::createNotFoundResponse();
        response.setStatusCode(401);
        response.setBody(json_body);
        response.setContentType("application/json");
        return response;
    }

    if (!params.count("key")) {
        std::string json_body = "{\"error\":\"Key is required\"}";
        HttpResponse response = HttpResponse::createBadRequestResponse();
        response.setBody(json_body);
        response.setContentType("application/json");
        return response;
    }

    std::string key = params.at("key");
    std::string value = _session_manager->getSessionData(current_session_id, key);

    std::ostringstream json_response;
    json_response << "{"
                 << "\"key\":\"" << key << "\","
                 << "\"value\":\"" << value << "\","
                 << "\"session_id\":\"" << current_session_id << "\""
                 << "}";

    return HttpResponse::createOkResponse(json_response.str(), "application/json");
}

HttpResponse SessionApiHandler::handleGetAllData(const std::map<std::string, std::string>& /* params */, const HttpRequest& request) {
    std::string current_session_id = getCurrentSessionId(request);

    if (current_session_id.empty()) {
        std::string json_body = "{\"error\":\"No active session\"}";
        HttpResponse response = HttpResponse::createNotFoundResponse();
        response.setStatusCode(401);
        response.setBody(json_body);
        response.setContentType("application/json");
        return response;
    }

    SessionManager::Session* session = _session_manager->getSession(current_session_id);
    if (!session) {
        std::string json_body = "{\"error\":\"Session not found or expired\"}";
        HttpResponse response = HttpResponse::createNotFoundResponse();
        response.setBody(json_body);
        response.setContentType("application/json");
        return response;
    }

    std::ostringstream json_response;
    json_response << "{"
                 << "\"session_id\":\"" << current_session_id << "\","
                 << "\"data\":{";

    bool first = true;
    for (std::map<std::string, std::string>::const_iterator it = session->data.begin(); it != session->data.end(); ++it) {
        if (!first) json_response << ",";
        json_response << "\"" << it->first << "\":\"" << it->second << "\"";
        first = false;
    }

    json_response << "}}";
    return HttpResponse::createOkResponse(json_response.str(), "application/json");
}

HttpResponse SessionApiHandler::handleCleanupExpired(const std::map<std::string, std::string>& /* params */) {
    _session_manager->cleanupExpiredSessions();
    return HttpResponse::createOkResponse("{\"status\":\"cleanup_completed\"}", "application/json");
}

HttpResponse SessionApiHandler::handleSessionApi(const HttpRequest& request) {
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
            HttpResponse response = HttpResponse::createBadRequestResponse();
            response.setBody(json_body);
            response.setContentType("application/json");
            return response;
        }

        std::string action = params.at("action");

        if (action == "create_session") {
            return handleCreateSession(params);
        } else if (action == "get_session_info") {
            return handleGetSessionInfo(params, request);
        } else if (action == "monitor_session_info") {
            return handleMonitorSessionInfo(params, request);
        } else if (action == "destroy_session") {
            return handleDestroySession(params, request);
        } else if (action == "set_data") {
            return handleSetData(params, request);
        } else if (action == "get_data") {
            return handleGetData(params, request);
        } else if (action == "get_all_data") {
            return handleGetAllData(params, request);
        } else if (action == "cleanup_expired") {
            return handleCleanupExpired(params);
        } else {
            std::ostringstream json_response;
            json_response << "{\"error\":\"Unknown action: " << action << "\"}";
            HttpResponse response = HttpResponse::createBadRequestResponse();
            response.setBody(json_response.str());
            response.setContentType("application/json");
            return response;
        }

    } catch (const std::exception& e) {
        std::ostringstream json_response;
        json_response << "{"
                     << "\"error\":\"Internal server error\","
                     << "\"message\":\"" << e.what() << "\""
                     << "}";
        HttpResponse response = HttpResponse::createServerErrorResponse();
        response.setBody(json_response.str());
        response.setContentType("application/json");
        return response;
    } catch (...) {
        std::string json_body = "{\"error\":\"Unknown internal server error\"}";
        HttpResponse response = HttpResponse::createServerErrorResponse();
        response.setBody(json_body);
        response.setContentType("application/json");
        return response;
    }
}