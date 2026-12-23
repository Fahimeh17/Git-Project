#ifndef PULLREQUEST_H
#define PULLREQUEST_H

#include <string>

struct PullRequest
{
    int id;
    std::string status;
    std::string source;
    std::string target;
    std::string title;

    PullRequest() : id(0) {}
};

#endif
