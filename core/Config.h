#ifndef CONFIG_H
#define CONFIG_H

#include <string>

class Config
{
private:
    std::string userName;
    std::string userEmail;
    std::string remotePath;

public:
    Config() {}

    const std::string &getUserName() const
    {
        return userName;
    }

    void setUserName(const std::string &value)
    {
        userName = value;
    }

    const std::string &getUserEmail() const
    {
        return userEmail;
    }

    void setUserEmail(const std::string &value)
    {
        userEmail = value;
    }

    const std::string &getRemotePath() const
    {
        return remotePath;
    }

    void setRemotePath(const std::string &value)
    {
        remotePath = value;
    }

    bool isRegistered() const
    {
        return !userName.empty() && !userEmail.empty();
    }
};

#endif
