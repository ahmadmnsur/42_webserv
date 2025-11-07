#include "SessionManager.hpp"

SessionManager* SessionManager::_instance = NULL;

SessionManager::SessionManager() {
    srand(time(NULL));
}

SessionManager::~SessionManager() {}

SessionManager* SessionManager::getInstance() {
    if (_instance == NULL) {
        _instance = new SessionManager();
    }
    return _instance;
}

std::string SessionManager::generateSessionId() {
    std::ostringstream oss;
    oss << "sess_" << time(NULL) << "_";
    
    // Add random characters
    const char chars[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    for (int i = 0; i < 16; ++i) {
        oss << chars[rand() % (sizeof(chars) - 1)];
    }
    
    return oss.str();
}

bool SessionManager::isSessionExpired(const Session& session) {
    time_t current_time = time(NULL);
    return (current_time - session.last_accessed) > DEFAULT_SESSION_TIMEOUT;
}

std::string SessionManager::createSession() {
    std::string session_id = generateSessionId();
    
    // Make sure session ID is unique
    while (_sessions.find(session_id) != _sessions.end()) {
        session_id = generateSessionId();
    }
    
    _sessions[session_id] = Session();
    
    std::cout << "Created new session: " << session_id << std::endl;
    return session_id;
}

SessionManager::Session* SessionManager::getSession(const std::string& session_id) {
    std::map<std::string, Session>::iterator it = _sessions.find(session_id);
    if (it == _sessions.end()) {
        return NULL; // Session not found
    }
    
    // Check if session has expired
    if (isSessionExpired(it->second)) {
        _sessions.erase(it);
        std::cout << "Session expired and removed: " << session_id << std::endl;
        return NULL;
    }
    
    // Update last accessed time
    it->second.last_accessed = time(NULL);
    return &(it->second);
}

void SessionManager::destroySession(const std::string& session_id) {
    std::map<std::string, Session>::iterator it = _sessions.find(session_id);
    if (it != _sessions.end()) {
        _sessions.erase(it);
        std::cout << "Session destroyed: " << session_id << std::endl;
    }
}

bool SessionManager::setSessionData(const std::string& session_id, const std::string& key, const std::string& value) {
    Session* session = getSession(session_id);
    if (session == NULL) {
        return false;
    }
    
    session->data[key] = value;
    return true;
}

std::string SessionManager::getSessionData(const std::string& session_id, const std::string& key) {
    Session* session = getSession(session_id);
    if (session == NULL) {
        return "";
    }
    
    std::map<std::string, std::string>::iterator it = session->data.find(key);
    return (it != session->data.end()) ? it->second : "";
}

void SessionManager::cleanupExpiredSessions() {
    std::map<std::string, Session>::iterator it = _sessions.begin();
    while (it != _sessions.end()) {
        if (isSessionExpired(it->second)) {
            std::cout << "Cleaning up expired session: " << it->first << std::endl;
            std::map<std::string, Session>::iterator to_delete = it;
            ++it;
            _sessions.erase(to_delete);
        } else {
            ++it;
        }
    }
}