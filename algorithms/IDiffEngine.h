#ifndef IDIFFENGINE_H
#define IDIFFENGINE_H

#include <string>

class IDiffEngine
{
public:
    virtual ~IDiffEngine() {}
    virtual std::string conflictText(const std::string &ours, const std::string &theirs) const = 0;
    virtual bool hasConflictMarkers(const std::string &text) const = 0;
};

#endif
