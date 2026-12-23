#ifndef VCSEXCEPTION_H
#define VCSEXCEPTION_H

#include <exception>
#include <string>

class VcsException : public std::exception
{
private:
    std::string message;

public:
    explicit VcsException(const std::string &message) : message(message) {}

    const char *what() const noexcept override
    {
        return message.c_str();
    }
};

#endif
