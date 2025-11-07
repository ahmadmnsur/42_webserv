#include <iostream>
#include <string>
#include <map>
#include <sstream>
#include <cstdlib>
#include <ctime>
#include <vector>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>

#include "../include/http/SessionManager.hpp"
#include "../include/http/CookieManager.hpp"

class SessionHandler {
private:
    SessionManager* _session_manager;
    CookieManager* _cookie_manager;
    std::map<std::string, std::string> _post_data;
    std::map<std::string, std::string> _get_data;
    std::map<std::string, std::string> _environment;

    std::string urlDecode(const std::string& str);
    std::string urlEncode(const std::string& str);
    void parsePostData();
    void parseGetData();
    void parseEnvironment();
    std::string getCurrentSessionId();
    void sendResponse(int status_code, const std::string& content_type, const std::string& body, const std::map<std::string, std::string>& extra_headers = std::map<std::string, std::string>());
    void sendJsonResponse(const std::string& json_body, int status_code = 200, const std::map<std::string, std::string>& extra_headers = std::map<std::string, std::string>());

public:
    SessionHandler();
    ~SessionHandler();

    void run();
};

std::string SessionHandler::urlDecode(const std::string& str) {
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

std::string SessionHandler::urlEncode(const std::string& str) {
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

void SessionHandler::parsePostData() {
    _post_data.clear();

    const char* content_length_str = getenv("CONTENT_LENGTH");
    if (!content_length_str) return;

    int content_length = atoi(content_length_str);
    if (content_length <= 0) return;

    std::string post_data;
    post_data.resize(content_length);

    // Read from stdin
    char buffer[1024];
    int total_read = 0;
    while (total_read < content_length) {
        int bytes_to_read = std::min(1024, content_length - total_read);
        int bytes_read = fread(buffer, 1, bytes_to_read, stdin);
        if (bytes_read <= 0) break;
        post_data.replace(total_read, bytes_read, buffer, bytes_read);
        total_read += bytes_read;
    }

    // Parse key=value pairs
    std::istringstream iss(post_data);
    std::string pair;
    while (std::getline(iss, pair, '&')) {
        size_t pos = pair.find('=');
        if (pos != std::string::npos) {
            std::string key = urlDecode(pair.substr(0, pos));
            std::string value = urlDecode(pair.substr(pos + 1));
            _post_data[key] = value;
        }
    }
}

void SessionHandler::parseGetData() {
    _get_data.clear();

    const char* query_string = getenv("QUERY_STRING");
    if (!query_string) return;

    std::string query(query_string);
    std::istringstream iss(query);
    std::string pair;
    while (std::getline(iss, pair, '&')) {
        size_t pos = pair.find('=');
        if (pos != std::string::npos) {
            std::string key = urlDecode(pair.substr(0, pos));
            std::string value = urlDecode(pair.substr(pos + 1));
            _get_data[key] = value;
        }
    }
}

void SessionHandler::parseEnvironment() {
    _environment.clear();

    // Copy relevant environment variables
    const char* env_vars[] = {
        "REQUEST_METHOD", "CONTENT_TYPE", "CONTENT_LENGTH",
        "QUERY_STRING", "HTTP_COOKIE", "REMOTE_ADDR",
        "HTTP_USER_AGENT", "HTTP_REFERER", "SERVER_PROTOCOL"
    };

    for (size_t i = 0; i < sizeof(env_vars) / sizeof(env_vars[0]); ++i) {
        const char* value = getenv(env_vars[i]);
        if (value) {
            _environment[env_vars[i]] = value;
        }
    }
}

std::string SessionHandler::getCurrentSessionId() {
    const char* http_cookie = getenv("HTTP_COOKIE");
    if (!http_cookie) return "";

    _cookie_manager->parseCookies(http_cookie);
    return _cookie_manager->getCookie("WEBSERV_SESSION_ID");
}

void SessionHandler::sendResponse(int status_code, const std::string& content_type, const std::string& body, const std::map<std::string, std::string>& extra_headers) {
    std::ostringstream response;

    // Status line
    response << "Status: " << status_code << "\r\n";

    // Content-Type
    response << "Content-Type: " << content_type << "\r\n";

    // Extra headers
    for (std::map<std::string, std::string>::const_iterator it = extra_headers.begin(); it != extra_headers.end(); ++it) {
        response << it->first << ": " << it->second << "\r\n";
    }

    // Content-Length
    response << "Content-Length: " << body.length() << "\r\n";

    // End of headers
    response << "\r\n";

    // Body
    response << body;

    std::cout << response.str();
}

void SessionHandler::sendJsonResponse(const std::string& json_body, int status_code, const std::map<std::string, std::string>& extra_headers) {
    sendResponse(status_code, "application/json", json_body, extra_headers);
}

SessionHandler::SessionHandler() {
    _session_manager = SessionManager::getInstance();
    _cookie_manager = new CookieManager();
    parseEnvironment();
    parseGetData();

    const char* request_method = getenv("REQUEST_METHOD");
    if (request_method && std::string(request_method) == "POST") {
        parsePostData();
    }
}

SessionHandler::~SessionHandler() {
    delete _cookie_manager;
}

void SessionHandler::run() {
    try {
        std::string action = _post_data.count("action") ? _post_data["action"] : _get_data.count("action") ? _get_data["action"] : "";

        if (action.empty()) {
            sendJsonResponse("{\"error\":\"No action specified\"}", 400);
            return;
        }

        std::string current_session_id = getCurrentSessionId();

        if (action == "create_session") {
            // Create new session
            std::string new_session_id = _session_manager->createSession();
            std::string initial_data = _post_data.count("initial_data") ? _post_data["initial_data"] : "{}";

            // Parse initial data (simple key=value format for now)
            std::istringstream data_stream(initial_data);
            std::string data_pair;
            while (std::getline(data_stream, data_pair, '&')) {
                size_t pos = data_pair.find('=');
                if (pos != std::string::npos) {
                    std::string key = urlDecode(data_pair.substr(0, pos));
                    std::string value = urlDecode(data_pair.substr(pos + 1));
                    _session_manager->setSessionData(new_session_id, key, value);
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

                std::map<std::string, std::string> headers;
                headers["Set-Cookie"] = _cookie_manager->setCookie("WEBSERV_SESSION_ID", new_session_id, 1800, "/");

                sendJsonResponse(json_response.str(), 200, headers);
            } else {
                sendJsonResponse("{\"error\":\"Failed to create session\"}", 500);
            }

        } else if (action == "get_session_info") {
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
                    sendJsonResponse(json_response.str());
                } else {
                    sendJsonResponse("{\"session_id\":null,\"status\":\"inactive\"}");
                }
            } else {
                sendJsonResponse("{\"session_id\":null,\"status\":\"inactive\"}");
            }

        } else if (action == "monitor_session_info") {
            // Read-only version that doesn't update last_accessed
            if (!current_session_id.empty()) {
                // We need to access session without updating access time
                // For now, we'll use the existing method (it updates access time)
                SessionManager::Session* session = _session_manager->getSession(current_session_id);
                if (session) {
                    std::ostringstream json_response;
                    json_response << "{"
                                 << "\"session_id\":\"" << current_session_id << "\","
                                 << "\"status\":\"active\","
                                 << "\"created_at\":" << session->created_at << ","
                                 << "\"last_accessed\":" << session->last_accessed
                                 << "}";
                    sendJsonResponse(json_response.str());
                } else {
                    sendJsonResponse("{\"session_id\":null,\"status\":\"inactive\"}");
                }
            } else {
                sendJsonResponse("{\"session_id\":null,\"status\":\"inactive\"}");
            }

        } else if (action == "destroy_session") {
            if (!current_session_id.empty()) {
                _session_manager->destroySession(current_session_id);

                std::ostringstream json_response;
                json_response << "{"
                             << "\"status\":\"destroyed\","
                             << "\"session_id\":\"" << current_session_id << "\""
                             << "}";

                std::map<std::string, std::string> headers;
                headers["Set-Cookie"] = _cookie_manager->deleteCookie("WEBSERV_SESSION_ID", "/");

                sendJsonResponse(json_response.str(), 200, headers);
            } else {
                sendJsonResponse("{\"status\":\"no_session\",\"message\":\"No active session to destroy\"}", 404);
            }

        } else if (action == "set_data") {
            if (current_session_id.empty()) {
                sendJsonResponse("{\"error\":\"No active session\"}", 401);
                return;
            }

            std::string key = _post_data.count("key") ? _post_data["key"] : "";
            std::string value = _post_data.count("value") ? _post_data["value"] : "";

            if (key.empty()) {
                sendJsonResponse("{\"error\":\"Key is required\"}", 400);
                return;
            }

            if (_session_manager->setSessionData(current_session_id, key, value)) {
                std::ostringstream json_response;
                json_response << "{"
                             << "\"status\":\"success\","
                             << "\"session_id\":\"" << current_session_id << "\","
                             << "\"key\":\"" << key << "\","
                             << "\"value\":\"" << value << "\","
                             << "\"timestamp\":" << time(NULL)
                             << "}";
                sendJsonResponse(json_response.str());
            } else {
                sendJsonResponse("{\"error\":\"Failed to save session data\"}", 500);
            }

        } else if (action == "get_data") {
            if (current_session_id.empty()) {
                sendJsonResponse("{\"error\":\"No active session\"}", 401);
                return;
            }

            std::string key = _post_data.count("key") ? _post_data["key"] : "";

            if (key.empty()) {
                sendJsonResponse("{\"error\":\"Key is required\"}", 400);
                return;
            }

            std::string value = _session_manager->getSessionData(current_session_id, key);

            std::ostringstream json_response;
            json_response << "{"
                         << "\"key\":\"" << key << "\","
                         << "\"value\":\"" << value << "\","
                         << "\"session_id\":\"" << current_session_id << "\""
                         << "}";

            sendJsonResponse(json_response.str());

        } else if (action == "get_all_data") {
            if (current_session_id.empty()) {
                sendJsonResponse("{\"error\":\"No active session\"}", 401);
                return;
            }

            SessionManager::Session* session = _session_manager->getSession(current_session_id);
            if (!session) {
                sendJsonResponse("{\"error\":\"Session not found or expired\"}", 404);
                return;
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
            sendJsonResponse(json_response.str());

        } else if (action == "cleanup_expired") {
            // Clean up expired sessions
            _session_manager->cleanupExpiredSessions();
            sendJsonResponse("{\"status\":\"cleanup_completed\"}");

        } else {
            std::ostringstream json_response;
            json_response << "{\"error\":\"Unknown action: " << action << "\"}";
            sendJsonResponse(json_response.str(), 400);
        }

    } catch (const std::exception& e) {
        std::ostringstream json_response;
        json_response << "{"
                     << "\"error\":\"Internal server error\","
                     << "\"message\":\"" << e.what() << "\""
                     << "}";
        sendJsonResponse(json_response.str(), 500);
    } catch (...) {
        sendJsonResponse("{\"error\":\"Unknown internal server error\"}", 500);
    }
}

int main() {
    SessionHandler handler;
    handler.run();
    return 0;
}