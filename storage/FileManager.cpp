#include "storage/FileManager.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <system_error>
#include "core/StorageException.h"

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
        throw StorageException("Cannot create folder: " + path);
}

std::string FileManager::readText(const std::string &path) const
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw StorageException("Cannot read file: " + path);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

void FileManager::writeText(const std::string &path, const std::string &content) const
{
    std::filesystem::path parent = std::filesystem::path(path).parent_path();
    if (!parent.empty())
        createDirectories(parent.string());
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file)
        throw StorageException("Cannot write file: " + path);
    file << content;
    file.close();
    if (!file)
        throw StorageException("Cannot write file: " + path);
}

MyArrayList<std::string> FileManager::listFiles(const std::string &path) const
{
    namespace fs = std::filesystem;
    MyArrayList<std::string> result;
    try
    {
        for (auto it = fs::recursive_directory_iterator(path); it != fs::recursive_directory_iterator(); ++it)
        {
            if (it->is_directory() && it->path().filename() == ".mygit")
                it.disable_recursion_pending();
            else if (it->is_regular_file())
                result.add(it->path().lexically_relative(path).generic_string());
        }
    }
    catch (const std::exception &)
    {
        throw StorageException("Cannot read folder: " + path);
    }
    return result;
}

MyArrayList<std::string> FileManager::listFolders(const std::string &path) const
{
    MyArrayList<std::string> result;
    try
    {
        for (const auto &entry : std::filesystem::directory_iterator(path))
            if (entry.is_directory())
                result.add(entry.path().filename().string());
    }
    catch (const std::exception &)
    {
        throw StorageException("Cannot read folder: " + path);
    }
    return result;
}

void FileManager::removeFile(const std::string &path) const
{
    std::error_code error;
    std::filesystem::remove(path, error);
    if (error)
        throw StorageException("Cannot delete file: " + path);
}

void FileManager::removeFolder(const std::string &path) const
{
    std::error_code error;
    std::filesystem::remove_all(path, error);
    if (error)
        throw StorageException("Cannot delete folder: " + path);
}

bool FileManager::removeIfEmpty(const std::string &path) const
{
    std::error_code error;
    if (!std::filesystem::is_empty(path, error) || error)
        return false;
    return std::filesystem::remove(path, error);
}

std::string FileManager::absolute(const std::string &base, const std::string &path) const
{
    try
    {
        std::filesystem::path given(path);
        if (given.is_relative())
            given = std::filesystem::path(base) / given;
        return std::filesystem::absolute(given).lexically_normal().generic_string();
    }
    catch (const std::exception &)
    {
        throw StorageException("Invalid path: " + path);
    }
}

bool FileManager::isMissingOrEmpty(const std::string &path) const
{
    std::error_code error;
    if (!std::filesystem::exists(path, error))
        return true;
    return std::filesystem::is_directory(path, error) && std::filesystem::is_empty(path, error);
}
