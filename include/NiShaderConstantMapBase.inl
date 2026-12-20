// PC 010A1478: the renderer-independent table. The D3D table (010EF544)
// overrides slots 2 and 4..9. Do not use these as its implementations.
#include <cstddef>
#include "NiShaderConstantMap.h"

#ifndef _WIN64
static_assert(sizeof(NiShaderConstantMap) == 0x0c, "Win32 constant map layout");
static_assert(offsetof(NiShaderConstantMap, m_eProgramType) == 8, "Win32 program type");
#endif

// @fnv 0x00a9be80
NiShaderConstantMap::NiShaderConstantMap(NiGPUProgram__ProgramType type)
    : m_eProgramType(type)
{
}

// 00A9BEB0: the deleting destructor runs NiRefObject cleanup, then sized
// delete only when requested. Let the compiler supply that decision.
NiShaderConstantMap::~NiShaderConstantMap() = default;

// PC virtual slots 2, 4, 5 and 6 share A9BD70 (ret 28h).
// @fnv 0x00a9bd70
unsigned int NiShaderConstantMap::SetConstant(const char*, unsigned int, unsigned int, unsigned int, unsigned int,
                                             const char*, unsigned int, unsigned int, const void*, bool)
{
    return 0x30;
}

// @fnv 0x00a9bd60
unsigned int NiShaderConstantMap::vf03(const char*, unsigned int, unsigned int, const char*)
{
    return 0x30;
}

unsigned int NiShaderConstantMap::vf04(const char*, unsigned int, unsigned int, unsigned int, unsigned int,
                                      const char*, unsigned int, unsigned int, const void*, bool)
{
    return 0x30;
}

unsigned int NiShaderConstantMap::vf05(const char*, unsigned int, unsigned int, unsigned int, unsigned int,
                                      const char*, unsigned int, unsigned int, const void*, bool)
{
    return 0x30;
}

unsigned int NiShaderConstantMap::vf06(const char*, unsigned int, unsigned int, unsigned int, unsigned int,
                                      const char*, unsigned int, unsigned int, const void*, bool)
{
    return 0x30;
}

// @fnv 0x00a9bd80
unsigned int NiShaderConstantMap::vf07(const char*, unsigned int, unsigned int, unsigned int, unsigned int, const char*)
{
    return 0x30;
}

// @fnv 0x00a9bd90
unsigned int NiShaderConstantMap::vf08(const char*, unsigned int, const char*, unsigned int, int)
{
    return 0x30;
}

// Base slot 9 is a bare ret (A29680); D3D E87200 compacts the entries.
void NiShaderConstantMap::ResetShaderConstantMap() {}
