#include <cstdarg>
#include <cstdio>

// @fnv 0x00a305b0
// pdb: NiSprintf | NiD3DGPUProgramCache.obj | retail, upstream name already matches, high
// pdb params: pcDest, stDestSize, pcFormat, iRet
// pdb locals: kArgs
int __cdecl NiSprintf(char* buffer, unsigned int size, const char* format, ...)
{
    if (!size)
        return 1;
    va_list args;
    va_start(args, format);
    int result = vsprintf_s(buffer, size, format, args);
    va_end(args);
    buffer[size - 1] = 0;
    return result;
}
