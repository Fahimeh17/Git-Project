#include "storage/FileManager.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include "core/VcsException.h"

bool FileManager::isDirectory(const std::string &path) const
{
    std::error_code error;
    return std::filesystem::is_directory(path, error);
}

bool FileManager::isFile(const std::string &path) const
{
    std::error_code error;
    return std::filesystem::is_regular_file(path, error);
}

void FileManager::createDirectories(const std::string &path) const
{
    std::error_code error;
    std::filesystem::create_directories(path, error);
    if (error)
        throw VcsException("Cannot create folder: " + path);
}

std::string FileManager::readText(const std::string &path) const
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw VcsException("Cannot read file: " + path);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

void FileManager::writeText(const std::string &path, const std::string &content) const
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file)
        throw VcsException("Cannot write file: " + path);
    file << content;
    file.close();
    if (!file)
        throw VcsException("Cannot write file: " + path);
}
