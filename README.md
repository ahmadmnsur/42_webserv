# 🌐 WebServ - HTTP Server Implementation

<div align="center">

![WebServ Logo](https://img.shields.io/badge/WebServ-HTTP%20Server-blue?style=for-the-badge)
![C++](https://img.shields.io/badge/C%2B%2B-98-blue?style=for-the-badge&logo=c%2B%2B)
![42 School](https://img.shields.io/badge/42%20School-Beirut-black?style=for-the-badge&logo=42)

**A high-performance HTTP server built from scratch in C++98**

[▶️ Quick Start](#-quick-start) • [📚 Features](#-features) • [🏗️ Architecture](#️-architecture) • [🔧 Configuration](#-configuration) • [🧪 Testing](#-testing)

</div>

---

## 📋 Project Overview

WebServ is a sophisticated HTTP server implementation developed as part of the 42 School curriculum in Beirut. This project demonstrates advanced C++ programming, network programming, and HTTP protocol implementation skills.

**Built with ❤️ by Ahmad Mansour (Network & Configuration) and Fadel Al froukh (HTTP Implementation)**

---

## 🚀 Quick Start

### Prerequisites
- C++98 compatible compiler (g++)
- Make utility
- Unix-like operating system (Linux/macOS/WSL)

### Installation & Running

```bash
# Clone the repository
git clone <repository-url>
cd 42_webserv

# Build the server
make

# Run the server with default configuration
./webserv webserv_demo_simple.conf

# Access the server
open http://localhost:8080
```

### Build Commands
```bash
make          # Build the project
make clean    # Remove object files
make fclean   # Full clean (remove executable)
make re       # Full rebuild
```

---

## ✨ Features

### 🌍 HTTP Protocol Support
- **HTTP/1.0 & HTTP/1.1** compliant
- **Methods**: GET, POST, DELETE, HEAD
- **Keep-Alive** connections
- **Chunked transfer encoding**
- **Proper status codes** and error handling

### 🔒 Security Features
- **Path traversal protection** (../../../etc/passwd)
- **Request size limits** (configurable)
- **Input validation** and sanitization
- **Secure filename checking**
- **Non-blocking I/O** for DoS protection

### 🎯 Advanced Session Management
- **Server-side sessions** with 30-minute timeout
- **RESTful Session API** (`/session-api`)
- **JSON-based session data storage**
- **Real-time session monitoring**
- **Automatic cleanup** of expired sessions

### 🍪 Cookie Management
- **Complete HTTP cookie handling**
- **Cookie attributes** (max-age, path, secure, http-only)
- **URL encoding/decoding**
- **Cookie persistence** testing

### 🐘 CGI Support
- **Multiple languages**: Python (.py), PHP (.php), Shell (.sh)
- **Complete CGI environment** setup
- **POST data handling** for forms
- **Script execution** with proper piping

### 📁 File Management
- **Static file serving**
- **Directory listing** (autoindex)
- **File upload** handling
- **MIME type detection**
- **Custom error pages** (404, 500)

---

## 🏗️ Architecture

### Core Components

```
┌─────────────────┐    ┌──────────────────┐    ┌─────────────────┐
│   WebServer     │    │  SignalManager   │    │   ClientData    │
│                 │    │                  │    │                 │
│ • Main orchest- │    │ • Graceful       │    │ • Connection    │
│   ration        │    │   shutdown       │    │   state         │
│ • Poll() loop   │    │ • Signal handling│    │ • Buffers       │
│ • Multi-server  │    │                  │    │ • Metadata      │
└─────────────────┘    └──────────────────┘    └─────────────────┘
         │                       │                       │
         └───────────────────────┼───────────────────────┘
                                 │
         ┌───────────────────────▼───────────────────────┐
         │            ConnectionHandler                  │
         │                                               │
         │ • Request parsing & validation               │
         │ • Client connection management               │
         │ • Error handling                            │
         │ • I/O multiplexing (poll)                   │
         └───────────────────────┬───────────────────────┘
                                 │
         ┌───────────────────────▼───────────────────────┐
         │            RequestProcessor                    │
         │                                               │
         │ • URI routing to locations                   │
         │ • Method validation                          │
         │ • Size limit checking                        │
         │ • HTTP processor selection                  │
         └───────────────────────┬───────────────────────┘
                                 │
         ┌───────────────────────▼───────────────────────┐
         │         HttpProcessorFactory                 │
         │                                               │
         │ • GET: Static files, CGI, directory list     │
         │ • POST: Form data, file uploads              │
         │ • DELETE: File removal                       │
         │ • Strategy pattern implementation             │
         └───────────────────────────────────────────────┘
```

### Module Structure

```
src/
├── core/           # Server orchestration & signal handling
├── network/        # Socket management & connection handling
├── http/           # HTTP protocol implementation
├── config/         # Configuration parsing & validation
└── utils/          # File system utilities

include/
├── core/           # Core component headers
├── network/        # Network layer headers
├── http/           # HTTP implementation headers
├── config/         # Configuration headers
└── utils/          # Utility headers
```

---

## ⚙️ Configuration

### Configuration File Format

WebServ uses a custom configuration format similar to Nginx:

```nginx
# Server configuration
server {
    listen 127.0.0.1:8080;
    server_name localhost;
    client_max_body_size 1mb;

    # Error pages
    error_page 404 ./www/404.html;
    error_page 500 ./www/500.html;

    # Main location
    location / {
        root ./www;
        index index.html;
        methods GET POST DELETE;
        autoindex on;
    }

    # CGI scripts location
    location /cgi-bin {
        methods GET POST;
        cgi_extensions .py /usr/bin/python3
                     .php /usr/bin/php
                     .sh /bin/bash;
    }

    # File upload location
    location /upload {
        methods GET POST DELETE;
        root ./www;
        upload_path ./www/upload;
        autoindex on;
    }

    # Demo section
    location /demo {
        methods GET;
        root ./www;
        autoindex on;
    }

    # Redirect examples
    location /redirect {
        redirect 301 /;
    }

    location /old-page {
        redirect 302 /demo/;
    }
}
```

### Configuration Options

| Directive | Description | Example |
|-----------|-------------|---------|
| `listen` | Server address and port | `127.0.0.1:8080` |
| `server_name` | Server name for virtual hosting | `localhost` |
| `client_max_body_size` | Maximum request body size | `1mb` |
| `error_page` | Custom error page | `404 ./www/404.html` |
| `root` | Document root directory | `./www` |
| `index` | Default directory files | `index.html` |
| `methods` | Allowed HTTP methods | `GET POST DELETE` |
| `autoindex` | Enable directory listing | `on/off` |
| `cgi_extensions` | CGI script handlers | `.py /usr/bin/python3` |
| `upload_path` | File upload directory | `./www/upload` |
| `redirect` | URL redirection | `301 /` |

---

## 🧪 Testing & Demo

### Built-in Demo Interface

Access `http://localhost:8080` for a comprehensive demo suite:

#### 🏠 Main Demo Page (`/`)
- **Feature overview** with interactive examples
- **Navigation** to all testing interfaces
- **Real-time server status** monitoring

#### 🔐 Session Management (`/sessions/`)
- **Create sessions** with custom JSON data
- **Session data CRUD** operations
- **Real-time session monitoring** and logging
- **Session persistence testing**
- **API testing interface** for session endpoints

#### 🍪 Cookie Testing (`/cookies/`)
- **Set cookies** with custom attributes
- **Cookie persistence** verification
- **Multiple tab support** testing
- **Cookie monitoring** and logging

#### 📁 File Upload (`/upload`)
- **Drag-and-drop file uploads**
- **Upload progress tracking**
- **File management** (view/delete uploaded files)

#### 🐘 CGI Testing (`/cgi-bin/`)
- **Environment variable display**
- **POST data handling** examples
- **Multi-language CGI** scripts

### Testing with curl

```bash
# Basic GET request
curl http://localhost:8080/

# Session management
curl -X POST http://localhost:8080/session-api \
  -d "action=create_session&initial_data={\"user\":\"test\"}"

# File upload
curl -X POST http://localhost:8080/upload/ \
  -F "file=@test.txt"

# CGI execution
curl -d "name=World" http://localhost:8080/cgi-bin/hello.py

# Cookie testing
curl -b "test_cookie=value" http://localhost:8080/cookies/
```

### Session API Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/session-api` | POST | Session management API |
| Parameters: `action` | | |
| `create_session` | | Create new session with data |
| `get_session_info` | | Get current session information |
| `set_data` | | Set session key-value pair |
| `get_data` | | Get session data by key |
| `get_all_data` | | Get all session data |
| `destroy_session` | | Destroy current session |
| `monitor_session_info` | | Monitor session changes |

---

## 🔧 Development

### Code Standards
- **C++98** compliance
- **RAII** pattern for resource management
- **Exception safety** throughout codebase
- **Modular design** with clear separation of concerns
- **Comprehensive error handling**

### Project Structure
```
Webserv-1/
├── include/              # Header files
│   ├── core/            # Core server logic
│   ├── http/            # HTTP protocol implementation
│   ├── network/         # Network & socket management
│   ├── config/          # Configuration parsing
│   └── utils/           # Utility functions
├── src/                 # Source files
├── cgi-bin/             # CGI scripts
├── www/                 # Web content & demos
├── www_test/           # Test content
├── docs/               # Documentation
├── Makefile            # Build system
└── webserv_demo_simple.conf # Example configuration
```

### Memory Management
- **Automatic cleanup** through destructors
- **Non-blocking I/O** to prevent resource exhaustion
- **Connection pooling** with timeout management
- **Proper socket** and file descriptor management

---

## 🛠️ Troubleshooting

### Common Issues

**Server won't start:**
```bash
# Check if port is already in use
netstat -tlnp | grep :8080
# Or use different port in config
```

**CGI scripts not working:**
```bash
# Check script permissions
chmod +x cgi-bin/*.py cgi-bin/*.sh
# Verify interpreter paths
which python3 php
```

**File uploads failing:**
```bash
# Create upload directory
mkdir -p www/upload
chmod 755 www/upload
```

### Debug Mode
The server provides comprehensive logging:
- **Connection information** (IP, port, timestamps)
- **Request details** (method, URI, headers)
- **Error messages** with context
- **Session activity** tracking

---

## 📖 Learning Objectives

This project demonstrates mastery of:

### Network Programming
- **Socket programming** with non-blocking I/O
- **TCP/IP** communication protocols
- **I/O multiplexing** with poll()
- **Connection lifecycle** management

### HTTP Protocol
- **Request/response** cycle implementation
- **HTTP/1.1** features and compliance
- **MIME types** and content handling
- **Status codes** and error handling

### System Programming
- **Process management** for CGI execution
- **Signal handling** for graceful shutdown
- **File system operations** with security
- **Memory management** and resource cleanup

### Software Architecture
- **Object-oriented design** patterns
- **Modular architecture** with clear interfaces
- **Error handling** and exception safety
- **Configuration parsing** and validation

---

## 🎯 Project Significance

WebServ represents a **complete HTTP server implementation** that goes beyond typical educational projects. Key achievements:

- **Production-ready features** uncommon in student projects
- **Advanced session management** system
- **Comprehensive security** considerations
- **Extensible architecture** for future enhancements
- **Rich testing suite** for validation and demonstration

This implementation showcases **professional-level C++ development** while maintaining the educational constraints of the 42 School curriculum.

---

<div align="center">

**🚀 Ready to serve your web content!**

Built with passion for web technologies and system programming.


</div>
