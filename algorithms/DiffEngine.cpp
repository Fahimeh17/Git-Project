#include "algorithms/DiffEngine.h"

#include <sstream>

std::string DiffEngine::withNewLine(const std::string &text)
{
    if (text.empty() || text.back() == '\n')
        return text;
    return text + "\n";
}

std::string DiffEngine::conflictText(const std::string &ours, const std::string &theirs) const
{
    return "<<<<<<< ours\n" + withNewLine(ours) + "=======\n" + withNewLine(theirs) + ">>>>>>> theirs\n";
}

bool DiffEngine::hasConflictMarkers(const std::string &text) const
{
    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line == "<<<<<<< ours" || line == "=======" || line == ">>>>>>> theirs")
            return true;
    }
    return false;
}
