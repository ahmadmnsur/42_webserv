#ifndef SESSIONAPIHANDLER_HPP
#define SESSIONAPIHANDLER_HPP

#include <string>
#include <map>
#include "SessionManager.hpp"
#include "CookieManager.hpp"
#include "HttpRequest.hpp"
#include "HttpResponse.hpp"

class SessionApiHandler {
private:
    SessionManager* _session_manager;
    CookieManager* _cookie_manager;

    std::string urlDecode(const std::string& str);
    std::string urlEncode(const std::string& str);
    std::map<std::string, std::string> parseFormData(const std::string& data);
    std::string getCurrentSessionId(const HttpRequest& request);
    std::string createJsonResponse(const std::string& json_body, int status_code = 200);

    // API handlers
    HttpResponse handleCreateSession(const std::map<std::string, std::string>& params);
    HttpResponse handleGetSessionInfo(const std::map<std::string, std::string>& params, const HttpRequest& request);
    HttpResponse handleMonitorSessionInfo(const std::map<std::string, std::string>& params, const HttpRequest& request);
    HttpResponse handleDestroySession(const std::map<std::string, std::string>& params, const HttpRequest& request);
    HttpResponse handleSetData(const std::map<std::string, std::string>& params, const HttpRequest& request);
    HttpResponse handleGetData(const std::map<std::string, std::string>& params, const HttpRequest& request);
    HttpResponse handleGetAllData(const std::map<std::string, std::string>& params, const HttpRequest& request);
    HttpResponse handleCleanupExpired(const std::map<std::string, std::string>& params);

public:
    SessionApiHandler();
    ~SessionApiHandler();

    HttpResponse handleSessionApi(const HttpRequest& request);
};

#endif