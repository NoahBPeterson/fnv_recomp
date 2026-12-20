// Win32 recording test. Only the texture supplier and engine-owned storage are
// fixtures; run the real terrain setters, reference counting and game allocator.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 and enabled assertions
#endif
#include <cassert>
#include <cstdio>
#include <cstring>
#include <climits>
#include "BSShaderManager.h"
#include <intrin.h>
#define FNV64_NIPOINTER_INLINE_BODIES
#include "BSShaderPPLightingProperty.h"
#include "BGSTextureSet.h"
#include "TESLandTexture.h"
#include "NiTexture.h"
#include "fnv_native_allocator.h"
#include "fnv_native_nirefobject.inl"

namespace {
template<class T> struct Storage {
    alignas(T) unsigned char bytes[sizeof(T)]{};
    T* get() { return reinterpret_cast<T*>(bytes); }
};

Storage<TESLandTexture> fallback;
int fallbackCalls;
int TESLandTexture_GetDefaultTexture()
{
    ++fallbackCalls;
    return reinterpret_cast<int>(fallback.get());
}

Storage<NiTexture> texture;
BSTextureSet* suppliers[7];
unsigned calls;
void __fastcall getTexture(BSTextureSet* self, void*, BSShaderProperty::TextureTypeEnum row,
                           NiPointer<NiTexture>& output)
{
    assert(calls < 42 && self == suppliers[calls / 6] && row == calls % 6);
    ++calls;
    output = texture.get();
}
}

#include "landscape_bodies.inl"
#include "texture_set_smoke.inl"

int main()
{
    assert(FnvMemory::Initialize());
    Storage<BSShaderPPLightingProperty> shader;
    auto* p = shader.get();
    // Keep one external reference alive throughout the test.
    NiTexture* t = texture.get();
    t->IncRefCount();
    CheckTextureSet(t);
    TexData_b68660 renderer{};
    t->m_pkRendererData = reinterpret_cast<NiTexture::RendererData*>(&renderer);
    p->iTextureCount = 2;
    for (auto& row : p->spTextures)
    {
        row = new NiPointer<NiTexture>[2];
        row[0] = t;
    }
    assert(t->GetRefCount() == 7);
    p->pbGlossMap = new bool[2];
    p->pSpecularExponent = new unsigned char[2];
    p->SetForLandscapeTextures();
    assert(p->iTextureCount == 10 && t->GetRefCount() == 7);
    for (auto row : p->spTextures)
    {
        assert(row[0].m_pObject == t);
        for (int i = 1; i < 10; ++i)
            assert(!row[i].m_pObject);
    }
    auto* first = p->spTextures[0];
    p->SetForLandscapeTextures();
    assert(first == p->spTextures[0]);

    // The PC setter checks exactly nine and does not consume its tenth value.
    p->iTextureCount = 9;
    p->pSpecularExponent[9] = 0xaa;
    p->SetLandscapeSpecularExponents(11,12,13,14,15,16,17,18,19,20);
    p->iTextureCount = 10;
    p->SetLandscapeSpecularExponents(21,22,23,24,25,26,27,28,29,30);
    for (int i = 0; i < 9; ++i)
        assert(p->pSpecularExponent[i] == 11 + i);
    assert(p->pSpecularExponent[9] == 0xaa);

    void* table[38]{};
    table[36] = reinterpret_cast<void*>(getTexture);
    Storage<BGSTextureSet> sets[7];
    Storage<TESLandTexture> records[7];
    TESLandTexture* layer[6]{};
    for (int i = 0; i < 7; ++i)
    {
        records[i].get()->pTextureSet = sets[i].get();
        suppliers[i] = sets[i].get();
        assert(reinterpret_cast<unsigned char*>(suppliers[i]) == sets[i].bytes + 0x30);
        *reinterpret_cast<void***>(suppliers[i]) = table;
        if (i)
            layer[i - 1] = records[i].get();
    }
    fallback.get()->pTextureSet = sets[0].get();
    for (int format = 0; format <= 7; ++format)
    {
        renderer.m_eFormat.m_iType = format;
        calls = 0;
        SetLandTextures(p, format ? records[0].get() : nullptr, layer);
        assert(calls == 42 && p->usLandscapeTextures == 6 && t->GetRefCount() == 43);
        for (int i = 0; i < 7; ++i)
        {
            assert(p->pbGlossMap[i] == (format == 1 || format == 5 || format == 6));
            assert(p->pSpecularExponent[i] == 0);
        }
    }
    assert(fallbackCalls == 1);
    p->SetLandscapeTextureSet(2, nullptr);
    assert(p->usLandscapeTextures == 1 && t->GetRefCount() == 37);
    for (auto row : p->spTextures)
        assert(!row[2].m_pObject);
    for (int i = 0; i < 7; ++i)
        p->SetLandscapeTextureSet(i, nullptr);
    assert(p->usLandscapeTextures == 0 && t->GetRefCount() == 1);
    for (auto row : p->spTextures)
        delete[] row;
    delete[] p->pbGlossMap;
    delete[] p->pSpecularExponent;
    std::puts("Win32 landscape: texture rows, fallback, formats, refcounts and specular gates passed");
}
