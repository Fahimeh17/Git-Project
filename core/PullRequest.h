#ifndef PULLREQUEST_H
#define PULLREQUEST_H

#include <string>

class PullRequest
{
private:
    int id;
    std::string status;
    std::string source;
    std::string target;
    std::string title;

public:
    PullRequest() : id(0) {}

    int getId() const
    {
        return id;
    }

    void setId(int value)
    {
        id = value;
    }

    const std::string &getStatus() const
    {
        return status;
    }

    void setStatus(const std::string &value)
    {
        status = value;
    }

    const std::string &getSource() const
    {
        return source;
    }

    void setSource(const std::string &value)
    {
        source = value;
    }

    const std::string &getTarget() const
    {
        return target;
    }

    void setTarget(const std::string &value)
    {
        target = value;
    }

    const std::string &getTitle() const
    {
        return title;
    }

    void setTitle(const std::string &value)
    {
        title = value;
    }
};

#endif
