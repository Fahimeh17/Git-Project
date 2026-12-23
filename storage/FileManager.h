#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>

class FileManager
{
public:
    bool isDirectory(const std::string &path) const;
    bool isFile(const std::string &path) const;
    void createDirectories(const std::string &path) const;
    std::string readText(const std::string &path) const;
    void writeText(const std::string &path, const std::string &content) const;
};

#endif
