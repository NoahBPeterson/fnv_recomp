#pragma once
#include <string.h>
#include "NiPath.h"
// Converts forward slashes to backslashes, removes repeated backslashes after the first two characters, and returns whether either change occurred.
// @fnv 0x00aa2a00
// src: GAMEBRYO_LIB 0x00aa2a00
// pdb: NiPath::Standardize | NiPath.obj | debug, upstream name already matches, high
// pdb params: pcPath
// pdb locals: bModified, bLastCharWasSlash, uiWrite, uiLen, uiRead, c, bThisCharIsSlash
bool NiPath_Standardize(char* pcPath)
{
    bool changed = false;
    if (!pcPath)
        return changed;
    unsigned int len = strlen(pcPath);
    bool prevSlash = false;
    unsigned int out = 0;
    for (unsigned int i = 0; i < len; i++)
    {
        char cChar = pcPath[i];
        if (cChar == '/')
        {
            changed = true;
            cChar = 0x5c;
        }
        bool isSlash = (cChar == 0x5c);
        if (isSlash && prevSlash && i > 1)
        {
            changed = true;
        }
        else
        {
            pcPath[out] = cChar;
            prevSlash = isSlash;
            out++;
        }
    }
    pcPath[out] = 0;
    return changed;
}
