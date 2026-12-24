#ifndef CONFLICT_H
#define CONFLICT_H

#include <string>

class Conflict
{
private:
    std::string path;
    std::string ours;
    std::string theirs;

public:
    Conflict() {}

    Conflict(const std::string &path, const std::string &ours, const std::string &theirs)
        : path(path), ours(ours), theirs(theirs) {}

    const std::string &getPath() const
    {
        return path;
    }

    void setPath(const std::string &value)
    {
        path = value;
    }

    const std::string &getOurs() const
    {
        return ours;
    }

    void setOurs(const std::string &value)
    {
        ours = value;
    }

    const std::string &getTheirs() const
    {
        return theirs;
    }

    void setTheirs(const std::string &value)
    {
        theirs = value;
    }
};

#endif
