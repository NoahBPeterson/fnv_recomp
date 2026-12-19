
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

// ResolveRelativePath: resolve a path, strip leading "..\\" components from rel,
// and copy the result into out (cdecl, /MT /Od /GS /EHsc).

#include <cstdlib>
#include <cstring>

// @fnv 0x00afe830
// pdb: FileFinder::CombineFileNames | FileFinder.obj | retail, object-file run extension, low
// pdb params: apBase, apAddition, apOutput
// pdb locals: bfound, ilength, pdir, pdirectory, pslash, i
void __cdecl ResolveRelativePath(const char* aBasePath, const char* aRelPath, char* aOutPath)
{
    // ShaderIncludes::Open supplies a 260-byte output buffer.
    constexpr size_t capacity = 260;
    char directory[capacity];
    aOutPath[0] = 0;
    constexpr char parent[] = "..\\";
    if (std::strncmp(aRelPath, parent, sizeof(parent) - 1) != 0)
    {
        if (std::strlen(aRelPath) < capacity)
            ::strcpy_s(aOutPath, capacity, aRelPath);
        return;
    }

    if (::_splitpath_s(aBasePath, nullptr, 0, directory, capacity, nullptr, 0, nullptr, 0) != 0)
        return;
    size_t length = std::strlen(directory);
    if (length && directory[length - 1] == '\\')
        directory[--length] = 0;
    do
    {
        while (length && directory[length - 1] != '\\')
            --length;
        if (length)
            --length;
        directory[length] = 0;
        aRelPath += sizeof(parent) - 1;
    }
    while (std::strncmp(aRelPath, parent, sizeof(parent) - 1) == 0);

    // Leave room for the separator and terminator before calling the checked CRT.
    if (length > capacity - 2 || std::strlen(aRelPath) > capacity - 2 - length)
        return;
    ::strcpy_s(aOutPath, capacity, directory);
    ::strcat_s(aOutPath, capacity, "\\");
    ::strcat_s(aOutPath, capacity, aRelPath);
}
