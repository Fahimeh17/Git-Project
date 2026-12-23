#ifndef DIFFENGINE_H
#define DIFFENGINE_H

#include <string>

class DiffEngine
{
private:
    static std::string withNewLine(const std::string &text);

public:
    static std::string conflictText(const std::string &ours, const std::string &theirs);
    static bool hasConflictMarkers(const std::string &text);
};

#endif
