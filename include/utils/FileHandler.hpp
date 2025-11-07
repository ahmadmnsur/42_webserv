#ifndef FILEHANDLER_HPP
#define FILEHANDLER_HPP

#include <string>
#include <fstream>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>

class FileHandle {
private:
    std::ifstream* _ifstream;
    std::ofstream* _ofstream;
    std::string _path;
    bool _owns_stream;
    
public:
    // Constructor for reading
    explicit FileHandle(const std::string& path, std::ios::openmode mode = std::ios::in);
    
    // Constructor for writing
    FileHandle(const std::string& path, std::ios::openmode mode, bool create);
    
    ~FileHandle();
    
    bool isOpen() const;
    bool isValid() const;
    std::string readAll();
    bool write(const std::string& content);
    void close();
    
    // Non-copyable
private:
    FileHandle(const FileHandle&);
    FileHandle& operator=(const FileHandle&);
};

class FileHandler {
public:
    FileHandler();
    ~FileHandler();
    
    // File operations
    std::string readFile(const std::string& file_path) const;
    bool writeFile(const std::string& file_path, const std::string& content) const;
    bool deleteFile(const std::string& file_path) const;
    bool fileExists(const std::string& file_path) const;
    bool isDirectory(const std::string& path) const;
    bool isRegularFile(const std::string& path) const;
    
    // Directory operations  
    std::string generateDirectoryListing(const std::string& dir_path, 
                                        const std::string& uri) const;
    
    // Path operations
    std::string sanitizePath(const std::string& path) const;
    std::string getMimeType(const std::string& path) const;
    std::string urlDecode(const std::string& encoded) const;
    
    // Security checks
    bool isValidFilename(const std::string& filename) const;
    bool isPathTraversal(const std::string& path) const;
    
private:
    std::string getMimeTypeFromExtension(const std::string& extension) const;
};

// Directory Handle for RAII directory operations
class DirectoryHandle {
private:
    DIR* _dir;
    std::string _path;
    
public:
    explicit DirectoryHandle(const std::string& path);
    ~DirectoryHandle();
    
    bool isOpen() const;
    struct dirent* readEntry();
    void rewind();
    void close();
    
    // Non-copyable
private:
    DirectoryHandle(const DirectoryHandle&);
    DirectoryHandle& operator=(const DirectoryHandle&);
};

#endif