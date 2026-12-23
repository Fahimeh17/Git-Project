#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <string>
#include "datastructures/MyArrayList.h"

class FileManager
{
public:
    bool isDirectory(const std::string &path) const;
    bool isFile(const std::string &path) const;
    MyArrayList<std::string> listFiles(const std::string &path) const;
    MyArrayList<std::string> listFolders(const std::string &path) const;
    void removeFile(const std::string &path) const;
    std::string absolute(const std::string &base, const std::string &path) const;
    bool isMissingOrEmpty(const std::string &path) const;
    bool removeIfEmpty(const std::string &path) const;
    void removeFolder(const std::string &path) const;
    void createDirectories(const std::string &path) const;
    std::string readText(const std::string &path) const;
    void writeText(const std::string &path, const std::string &content) const;
};

#endif
