# ================================================================================
# 🌐 WebServ - HTTP Server Project
# ================================================================================

NAME = webserv

# ================================================================================
# 🔧 Compiler Configuration
# ================================================================================
CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -g -std=c++98

# Colors for output
RED    = \033[31m
GREEN  = \033[32m
YELLOW = \033[33m
BLUE   = \033[34m
PURPLE = \033[35m
CYAN   = \033[36m
WHITE  = \033[37m
RESET  = \033[0m
BOLD   = \033[1m

# ================================================================================
# 📁 Directory Structure
# ================================================================================
SRCDIR = src
OBJDIR = obj
INCDIR = include

# ================================================================================
# 📦 Source Files Organization
# ================================================================================
CORE_SOURCES = core/main.cpp \
               core/WebServer.cpp \
               core/SignalHandler.cpp \
               core/ClientData.cpp

HTTP_SOURCES = http/HttpRequest.cpp \
               http/HttpResponse.cpp \
               http/HttpConstants.cpp \
               http/HttpException.cpp \
               http/IHttpProcessor.cpp \
               http/GetHttpProcessor.cpp \
               http/PostHttpProcessor.cpp \
               http/DeleteHttpProcessor.cpp \
               http/HttpProcessorFactory.cpp \
               http/RequestProcessor.cpp \
               http/CookieManager.cpp \
               http/SessionManager.cpp \
               http/SessionApiHandler.cpp \
               http/CookieApiHandler.cpp

CONFIG_SOURCES = config/Location.cpp \
                 config/ServerConfig.cpp \
                 config/ConfigParser.cpp \
                 config/ConfigTokenizer.cpp \
                 config/ConfigValidator.cpp

NETWORK_SOURCES = network/SocketManager.cpp \
                  network/ConnectionHandler.cpp

UTILS_SOURCES = utils/FileHandler.cpp

# All sources
SOURCES = $(CORE_SOURCES) $(HTTP_SOURCES) $(CONFIG_SOURCES) $(NETWORK_SOURCES) $(UTILS_SOURCES)

# Object files
OBJECTS = $(SOURCES:%.cpp=$(OBJDIR)/%.o)

# ================================================================================
# 📋 Header Files Organization
# ================================================================================
CORE_HEADERS = $(INCDIR)/core/WebServer.hpp \
               $(INCDIR)/core/SignalManager.hpp \
               $(INCDIR)/core/ClientData.hpp

HTTP_HEADERS = $(INCDIR)/http/HttpRequest.hpp \
               $(INCDIR)/http/HttpResponse.hpp \
               $(INCDIR)/http/HttpConstants.hpp \
               $(INCDIR)/http/HttpException.hpp \
               $(INCDIR)/http/IHttpProcessor.hpp \
               $(INCDIR)/http/GetHttpProcessor.hpp \
               $(INCDIR)/http/PostHttpProcessor.hpp \
               $(INCDIR)/http/DeleteHttpProcessor.hpp \
               $(INCDIR)/http/HttpProcessorFactory.hpp \
               $(INCDIR)/http/RequestProcessor.hpp \
               $(INCDIR)/http/CookieManager.hpp \
               $(INCDIR)/http/SessionManager.hpp \
               $(INCDIR)/http/SessionApiHandler.hpp

CONFIG_HEADERS = $(INCDIR)/config/Location.hpp \
                 $(INCDIR)/config/ServerConfig.hpp \
                 $(INCDIR)/config/ConfigParser.hpp \
                 $(INCDIR)/config/ConfigTokenizer.hpp \
                 $(INCDIR)/config/ConfigValidator.hpp

NETWORK_HEADERS = $(INCDIR)/network/SocketManager.hpp \
                  $(INCDIR)/network/ConnectionHandler.hpp

UTILS_HEADERS = $(INCDIR)/utils/FileHandler.hpp

# All headers
HEADERS = $(CORE_HEADERS) $(HTTP_HEADERS) $(CONFIG_HEADERS) $(NETWORK_HEADERS) $(UTILS_HEADERS)

# ================================================================================
# 🎯 Build Targets
# ================================================================================

all: banner $(NAME)
	@echo "$(GREEN)$(BOLD)✅ Build completed successfully!$(RESET)"

banner:
	@echo "$(PURPLE)$(BOLD)"
	@echo "╔══════════════════════════════════════════════════════════════════════════════╗"
	@echo "║                          🌐 WebServ HTTP Server                              ║"
	@echo "║                           Building your project...                           ║"
	@echo "╚══════════════════════════════════════════════════════════════════════════════╝"
	@echo "$(RESET)"
	@echo "$(YELLOW)📦 Compiling $(words $(SOURCES)) source files...$(RESET)"

$(NAME): $(OBJECTS)
	@echo "$(BLUE)🔗 Linking object files...$(RESET)"
	@$(CXX) $(CXXFLAGS) -o $(NAME) $(OBJECTS)
	@echo "$(GREEN)✨ Executable '$(NAME)' created successfully!$(RESET)"

# Create object directories and compile
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp $(HEADERS) | $(OBJDIR)
	@mkdir -p $(dir $@)
	@echo "$(CYAN)⚙️  Compiling: $(notdir $<)$(RESET)"
	@$(CXX) $(CXXFLAGS) -I$(INCDIR) -I$(INCDIR)/core -I$(INCDIR)/http -I$(INCDIR)/config -I$(INCDIR)/network -I$(INCDIR)/utils -c $< -o $@

$(OBJDIR):
	@echo "$(YELLOW)📁 Creating object directories...$(RESET)"
	@mkdir -p $(OBJDIR)
	@mkdir -p $(OBJDIR)/core $(OBJDIR)/http $(OBJDIR)/config $(OBJDIR)/network $(OBJDIR)/utils

# ================================================================================
# 🧹 Cleaning Targets
# ================================================================================

clean:
	@echo "$(YELLOW)🧹 Cleaning object files...$(RESET)"
	@rm -rf $(OBJDIR)
	@echo "$(GREEN)✅ Object files cleaned!$(RESET)"

fclean: clean
	@echo "$(YELLOW)🗑️  Removing executable...$(RESET)"
	@rm -f $(NAME)
	@echo "$(GREEN)✅ Full clean completed!$(RESET)"

# ================================================================================
# 🌐 CGI Session Handler Target
# ================================================================================

cgi: cgi-bin/session-api
	@echo "$(GREEN)✅ CGI session handler built successfully!$(RESET)"

cgi-bin/session-api: src/http/SessionHandler.cpp $(OBJDIR)/http/CookieManager.o $(OBJDIR)/http/SessionManager.o
	@echo "$(BLUE)🔗 Building CGI session handler...$(RESET)"
	@mkdir -p cgi-bin
	@$(CXX) $(CXXFLAGS) -I$(INCDIR) -o $@ $^
	@chmod +x $@
	@echo "$(GREEN)✨ CGI executable '$@' created successfully!$(RESET)"

re: fclean all
	@echo "$(GREEN)🔄 Rebuild completed!$(RESET)"

.PHONY: all clean fclean re cgi debug banner