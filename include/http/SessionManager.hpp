#ifndef SESSIONMANAGER_HPP
#define SESSIONMANAGER_HPP

#include <string>
#include <map>
#include <ctime>
#include <cstdlib>
#include <sstream>
#include <iostream>

class SessionManager {
public:
    
    struct Session {
        std::map<std::string, std::string> data;
        time_t created_at;
        time_t last_accessed;
        
        Session() : created_at(time(NULL)), last_accessed(time(NULL)) {}
    };

private:
    static SessionManager* _instance;
    std::map<std::string, Session> _sessions;
    static const int DEFAULT_SESSION_TIMEOUT = 1800;

    SessionManager();

    std::string generateSessionId();

    bool isSessionExpired(const Session& session);

public:

    static SessionManager* getInstance();

    ~SessionManager();

    std::string createSession();

    Session* getSession(const std::string& session_id);

    void destroySession(const std::string& session_id);

    bool setSessionData(const std::string& session_id, const std::string& key, const std::string& value);

    std::string getSessionData(const std::string& session_id, const std::string& key);

    void cleanupExpiredSessions();
};

#endif