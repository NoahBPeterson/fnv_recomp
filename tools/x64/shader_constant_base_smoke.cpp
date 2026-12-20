// Exercise the real ten-slot renderer-independent map, not the D3D overrides.
#include "NiShaderConstantMap.h"
#include <cassert>
#include <cstdio>

__declspec(noinline) static void CheckBase(NiShaderConstantMap* map, NiGPUProgram__ProgramType type)
{
    const unsigned refs = map->GetRefCount();
    const unsigned live = NiRefObject::ms_lObjectCount;
    unsigned data = 0x12345678;
    assert(map->SetConstant("entry", 1, 2, 3, 4, "extra", 5, 6, &data, true) == 0x30);
    assert(map->vf03(nullptr, 1, 2, nullptr) == 0x30);
    assert(map->vf04(nullptr, 1, 2, 3, 4, nullptr, 5, 6, nullptr, false) == 0x30);
    assert(map->vf05("entry", 1, 2, 3, 4, "extra", 5, 6, &data, false) == 0x30);
    assert(map->vf06("entry", 1, 2, 3, 4, "extra", 5, 6, &data, true) == 0x30);
    assert(map->vf07(nullptr, 1, 2, 3, 4, nullptr) == 0x30);
    assert(map->vf08("entry", 1, "value", 2, -1) == 0x30);
    map->ResetShaderConstantMap();
    assert(map->m_eProgramType == type && map->GetRefCount() == refs);
    assert(NiRefObject::ms_lObjectCount == live && data == 0x12345678);
}

int main()
{
    const unsigned before = NiRefObject::ms_lObjectCount;
    for (int i = 0; i < NiGPUProgram__ProgramType_PROGRAM_MAX; ++i)
    {
        const auto type = static_cast<NiGPUProgram__ProgramType>(i);
        {
            NiShaderConstantMap local(type);
            assert(!local.GetRefCount() && NiRefObject::ms_lObjectCount == before + 1);
            CheckBase(&local, type);
            auto* heap = new NiShaderConstantMap(type);
            assert(heap && !heap->GetRefCount() && NiRefObject::ms_lObjectCount == before + 2);
            heap->IncRefCount();
            CheckBase(heap, type);
            heap->DecRefCount();
            assert(NiRefObject::ms_lObjectCount == before + 1);
        }
        assert(NiRefObject::ms_lObjectCount == before);
    }
    puts("PASS Win32 constant map base: 3 program types, 8 virtual calls, stack and final release.");
}
