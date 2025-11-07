#include "IHttpProcessor.hpp"
#include "HttpConstants.hpp"
#include <algorithm>
#include <sstream>
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <cstdlib>
#include <cstdio>
#include <vector>

std::string IHttpProcessor::sanitizePath(const std::string& path) const {
    std::string sanitized = path;
    
    size_t pos = 0;
    while ((pos = sanitized.find("//", pos)) != std::string::npos) {
        sanitized.replace(pos, 2, "/");
    }
    
    std::vector<std::string> components;
    std::istringstream iss(sanitized);
    std::string component;
    
    while (std::getline(iss, component, '/')) {
        if (component.empty() || component == ".") {
            continue;
        } else if (component == "..") {
            if (!components.empty()) {
                components.pop_back();
            }
        } else {
            components.push_back(component);
        }
    }
    
    std::string result = "/";
    for (size_t i = 0; i < components.size(); ++i) {
        if (i > 0) result += "/";
        result += components[i];
    }
    
    return result;
}

std::string IHttpProcessor::getMimeType(const std::string& path) const {
    size_t dot_pos = path.find_last_of('.');
    if (dot_pos == std::string::npos) {
        return "application/octet-stream";
    }
    
    std::string extension = path.substr(dot_pos + 1);
    std::transform(extension.begin(), extension.end(), extension.begin(), ::tolower);
    
    if (extension == "html" || extension == "htm") return "text/html";
    if (extension == "css") return "text/css";
    if (extension == "js") return "application/javascript";
    if (extension == "json") return "application/json";
    if (extension == "xml") return "application/xml";
    if (extension == "txt") return "text/plain";
    if (extension == "jpg" || extension == "jpeg") return "image/jpeg";
    if (extension == "png") return "image/png";
    if (extension == "gif") return "image/gif";
    if (extension == "svg") return "image/svg+xml";
    if (extension == "ico") return "image/x-icon";
    if (extension == "pdf") return "application/pdf";
    
    return "application/octet-stream";
}

std::string IHttpProcessor::urlDecode(const std::string& encoded) const {
    std::string decoded;
    for (size_t i = 0; i < encoded.length(); ++i) {
        if (encoded[i] == '%' && i + 2 < encoded.length()) {
            std::string hex = encoded.substr(i + 1, 2);
            char* end;
            unsigned long value = std::strtoul(hex.c_str(), &end, 16);
            if (end == hex.c_str() + 2) {
                decoded += static_cast<char>(value);
                i += 2;
            } else {
                decoded += encoded[i];
            }
        } else if (encoded[i] == '+') {
            decoded += ' ';
        } else {
            decoded += encoded[i];
        }
    }
    return decoded;
}

HttpResponse IHttpProcessor::executeCgiScript(const HttpRequest& request,
                                             const std::string& script_path,
                                             const std::string& interpreter_path) const {
    int pipefd_in[2];
    int pipefd_out[2];
    
    if (!setupCgiPipes(pipefd_in, pipefd_out)) {
        return HttpResponse::createServerErrorResponse();
    }
    
    pid_t pid = fork();
    if (pid == -1) {
        close(pipefd_in[0]);
        close(pipefd_in[1]);
        close(pipefd_out[0]);
        close(pipefd_out[1]);
        return HttpResponse::createServerErrorResponse();
    }
    
    if (pid == 0) {
        setupChildProcess(pipefd_in, pipefd_out);
        
        std::vector<std::string> env_strings = buildCgiEnvironment(request, script_path);
        
        if (!executeScript(interpreter_path, script_path, env_strings)) {
            exit(1);
        }
    } else {
        close(pipefd_in[0]);
        close(pipefd_out[1]);
        
        std::string body = request.getBody();
        if (!body.empty()) {
            write(pipefd_in[1], body.c_str(), body.length());
        }
        close(pipefd_in[1]);
        
        std::string cgi_output;
        char buffer[HttpConstants::CGI_BUFFER_SIZE];
        ssize_t bytes_read;
        
        while ((bytes_read = read(pipefd_out[0], buffer, sizeof(buffer))) > 0) {
            cgi_output.append(buffer, bytes_read);
        }
        close(pipefd_out[0]);
        
        int status;
        waitpid(pid, &status, 0);
        
        if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
            return parseCgiResponse(cgi_output);
        } else {
            return HttpResponse::createServerErrorResponse();
        }
    }
    
    return HttpResponse::createServerErrorResponse();
}

bool IHttpProcessor::isCgiScript(const std::string& uri, 
                                const Location* location,
                                std::string& interpreter_path) const {
    if (!location) {
        return false;
    }
    
    std::string file_extension;
    size_t dot_pos = uri.find_last_of('.');
    if (dot_pos != std::string::npos) {
        file_extension = uri.substr(dot_pos);
    }
    
    const std::map<std::string, std::string>& cgi_extensions = location->getCgiExtensions();
    std::map<std::string, std::string>::const_iterator cgi_it = cgi_extensions.find(file_extension);
    
    if (cgi_it != cgi_extensions.end()) {
        interpreter_path = cgi_it->second;
        return true;
    }
    
    return false;
}

std::vector<std::string> IHttpProcessor::buildCgiEnvironment(const HttpRequest& request,
                                                           const std::string& script_path) const {
    std::vector<std::string> env_strings;
    
    env_strings.push_back("REQUEST_METHOD=" + request.getMethod());
    env_strings.push_back("CONTENT_TYPE=" + request.getHeader(HttpConstants::HEADER_CONTENT_TYPE));
    
    std::ostringstream content_length_stream;
    content_length_stream << request.getBody().length();
    env_strings.push_back("CONTENT_LENGTH=" + content_length_stream.str());
    
    env_strings.push_back("SCRIPT_NAME=" + script_path);
    env_strings.push_back("PATH_INFO=" + script_path);
    
    // Extract and set query string from URI
    std::string uri = request.getUri();
    std::string query_string = "";
    size_t question_pos = uri.find('?');
    if (question_pos != std::string::npos) {
        query_string = uri.substr(question_pos + 1);
    }
    env_strings.push_back("QUERY_STRING=" + query_string);
    
    // Set HTTP_COOKIE environment variable
    std::string cookie_header = request.getHeader("cookie");
    env_strings.push_back("HTTP_COOKIE=" + cookie_header);
    
    env_strings.push_back("SERVER_PROTOCOL=" + std::string(HttpConstants::HTTP_VERSION_1_1));
    env_strings.push_back("GATEWAY_INTERFACE=CGI/1.1");
    env_strings.push_back("SERVER_NAME=localhost");
    env_strings.push_back("SERVER_PORT=8080");
    env_strings.push_back("PATH=/usr/bin:/bin");
    
    return env_strings;
}

HttpResponse IHttpProcessor::parseCgiResponse(const std::string& cgi_output) const {
    // Find the end of headers
    size_t header_end = cgi_output.find("\r\n\r\n");
    size_t separator_length = 4;
    if (header_end == std::string::npos) {
        header_end = cgi_output.find("\n\n");
        separator_length = 2;
        if (header_end == std::string::npos) {
            // No headers found, treat entire output as body
            return HttpResponse::createOkResponse(cgi_output, "text/plain");
        }
    }
    
    // Extract headers and body
    std::string headers_section = cgi_output.substr(0, header_end);
    std::string body = cgi_output.substr(header_end + separator_length);
    
    
    // Create response
    HttpResponse response;
    response.setStatusCode(200);
    
    // Parse CGI headers
    std::string content_type = "text/html"; // Default
    std::istringstream header_stream(headers_section);
    std::string line;
    
    while (std::getline(header_stream, line)) {
        // Remove \r if present
        if (!line.empty() && line[line.length()-1] == '\r') {
            line.erase(line.length()-1);
        }
        
        if (line.empty()) continue;
        
        // Parse header: "Name: Value"
        size_t colon_pos = line.find(':');
        if (colon_pos != std::string::npos) {
            std::string header_name = line.substr(0, colon_pos);
            std::string header_value = line.substr(colon_pos + 1);
            
            
            // Trim whitespace
            while (!header_value.empty() && header_value[0] == ' ') {
                header_value.erase(0, 1);
            }
            // Also trim trailing whitespace
            while (!header_value.empty() && (header_value[header_value.length() - 1] == ' ' || header_value[header_value.length() - 1] == '\t')) {
                header_value.erase(header_value.length() - 1, 1);
            }
            
            // Handle special headers
            if (header_name == "Content-Type") {
                content_type = header_value;
            } else if (header_name == "Status") {
                // Parse status code from "200 OK" format
                std::istringstream status_stream(header_value);
                int status_code;
                status_stream >> status_code;
                response.setStatusCode(status_code);
            } else if (header_name == "Set-Cookie") {
                // Use the cookie-specific method to handle multiple cookies properly
                response.setCookieFromString(header_value);
            } else {
                // Add other headers
                response.setHeader(header_name, header_value);
            }
        }
    }
    
    // Set body and content type
    response.setBody(body);
    response.setContentType(content_type);
    
    return response;
}

std::string IHttpProcessor::parseCgiOutput(const std::string& cgi_output) const {
    size_t header_end = cgi_output.find(HttpConstants::HEADER_SEPARATOR);
    if (header_end == std::string::npos) {
        header_end = cgi_output.find("\n\n");
        if (header_end != std::string::npos) {
            return cgi_output.substr(header_end + 2);
        }
        return cgi_output;
    }
    
    return cgi_output.substr(header_end + 4);
}

bool IHttpProcessor::setupCgiPipes(int pipefd_in[2], int pipefd_out[2]) const {
    return (pipe(pipefd_in) != -1) && (pipe(pipefd_out) != -1);
}

void IHttpProcessor::setupChildProcess(int pipefd_in[2], int pipefd_out[2]) const {
    dup2(pipefd_in[0], STDIN_FILENO);
    dup2(pipefd_out[1], STDOUT_FILENO);
    
    close(pipefd_in[0]);
    close(pipefd_in[1]);
    close(pipefd_out[0]);
    close(pipefd_out[1]);
}

bool IHttpProcessor::executeScript(const std::string& interpreter_path,
                                  const std::string& script_path,
                                  const std::vector<std::string>& env_strings) const {
    std::vector<char*> env_array;
    for (size_t i = 0; i < env_strings.size(); ++i) {
        env_array.push_back(const_cast<char*>(env_strings[i].c_str()));
    }
    env_array.push_back(NULL);
    
    char* args[] = {
        const_cast<char*>(interpreter_path.c_str()),
        const_cast<char*>(script_path.c_str()),
        NULL
    };
    
    execve(interpreter_path.c_str(), args, &env_array[0]);
    std::cerr << "Failed to execute CGI script" << std::endl;
    return false;
}