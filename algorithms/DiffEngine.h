#ifndef DIFFENGINE_H
#define DIFFENGINE_H

#include <string>
#include "algorithms/IDiffEngine.h"

class DiffEngine : public IDiffEngine
{
private:
    static std::string withNewLine(const std::string &text);

public:
    std::string conflictText(const std::string &ours, const std::string &theirs) const override;
    bool hasConflictMarkers(const std::string &text) const override;
};

#endif
