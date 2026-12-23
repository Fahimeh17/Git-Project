#ifndef CONFIG_H
#define CONFIG_H

#include <string>

struct Config
{
    std::string userName;
    std::string userEmail;
    std::string remotePath;

    bool isRegistered() const
    {
        return !userName.empty() && !userEmail.empty();
    }
};

#endif
