#include "NiShaderLibraryDesc.h"
#include "NiShaderLibraryMap.h"
#include "fnv_native_allocator.h"
#include <cstdlib>
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>

// The abstract interface is not a renderer. Dispatch to these slots is an error.
struct NameFixture : NiShaderLibrary
{
    NiShader* CreateShader(NiRenderer*, const char*, unsigned) override { std::abort(); }
    bool ReleaseShader(NiShader*) override { std::abort(); }
    bool ReleaseShaderByName(const char*, unsigned) override { std::abort(); }
    NiShaderLibraryDesc* GetLibraryDesc() override { std::abort(); }
};

int main()
{
    static_assert(offsetof(NiShaderLibrary, m_pcName) == 8);
    static_assert(sizeof(ShaderLibraryRef) == 4);
    assert(FnvMemory::Initialize());
    const auto live = NiRefObject::ms_lObjectCount;
    auto& fixture = *new NameFixture;
    char name[] = "Water";
    fixture.m_pcName = name;
    assert(fixture.GetName() == name && !fixture.GetRefCount());
    fixture.IncRefCount();
    {
        ShaderLibraryRef first(&fixture), second(first), third;
        third = second;
        assert(fixture.GetRefCount() == 4);
        third = first;
        assert(fixture.GetRefCount() == 4);
        third = ShaderLibraryRef();
        assert(fixture.GetRefCount() == 3);
    }
    assert(fixture.GetRefCount() == 1);
    fixture.DecRefCount();
    assert(NiRefObject::ms_lObjectCount == live);
    static_assert(sizeof(NiShaderLibraryDesc) == 0x48);
    static_assert(offsetof(NiShaderLibraryDesc, m_ppShaders) == 0x3c);
    static_assert(offsetof(NiShaderLibraryDesc, m_usShaderCount) == 0x44);
    NiShaderLibraryDesc library{};
    assert(library.GetShaderCount() == 0);
    unsigned char* bytes = reinterpret_cast<unsigned char*>(&library);
    std::memset(bytes + 0x40, 0x5a, 8);
    for (unsigned count = 0; count <= 0xffff; ++count)
    {
        const unsigned short word = static_cast<unsigned short>(count);
        std::memcpy(bytes + 0x44, &word, sizeof(word));
        assert(library.GetShaderCount() == count);
    }
    int first = 0, last = 0;
    void* slots[] = {&first, nullptr, &last};
    library.m_ppShaders = slots;
    library.m_usShaderCount = 3;
    const auto before = library;
    assert(library.GetShaderDesc(0) == &first);
    assert(!library.GetShaderDesc(1));
    assert(library.GetShaderDesc(2) == &last);
    slots[2] = &first;
    assert(library.GetShaderDesc(2) == &first);
    assert(std::memcmp(&library, &before, sizeof(library)) == 0);
    std::puts("Win32 shader library: unsigned counts and borrowed descriptor array passed");
}
