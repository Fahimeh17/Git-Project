#ifndef TEXTLINES_H
#define TEXTLINES_H

#include <string>
#include "datastructures/MyArrayList.h"

inline std::string joinLines(const MyArrayList<std::string> &lines)
{
    std::string result;
    for (int i = 0; i < lines.size(); i++)
    {
        if (i > 0)
            result += "\n";
        result += lines.get(i);
    }
    return result;
}

#endif
