// Real Win32 shader layouts and upload methods; record both sides of the handoff.
#include <cassert>
#include <type_traits>
#include <cstdio>
#include <cstring>
#include "BSSkinBinding.h"
#include "NiShaderConstantMapEntry.h"
#include "NiD3DShaderConstantMap.h"
#include "NiBound.h"
#include "NiTransform.h"
#include "BSShader.h"
#include "NiD3DPixelShader.h"
class NiD3DVertexDeclaration;
class BSShaderNoLightingProperty;
class GraphicsRenderer;
#include "src/bsshader/lighting30shader.h"
#include "src/bsshader/lighting30shader_packet.h"
#include "src/bsshader/shadowlightshader_decls.h"

NiRenderer* DAT_011f9508 = nullptr;
NiD3DPass* DAT_0126f74c = nullptr;

// The pass holds borrowed entries for the duration of each case.
using Entry = NiShaderConstantMapEntry;
template<> NiPointer<Entry>::NiPointer() : m_pObject(nullptr) {}
template<> NiPointer<Entry>::~NiPointer() { assert(!m_pObject); }
namespace Lighting30 { NiPointer<Entry> vertexEntries[17]; }
namespace BSBatchPass { NiPointer<Entry> vertexConstants[22]; }

#include "skin_binding_bodies.inl"

static_assert(offsetof(NiD3DPass, m_spVertexShader) == 0x5c);
static_assert(offsetof(BSShaderNoLighting, m_pShaderConstantMapEntry5) == 0x180);
static_assert(offsetof(GeometryDecalShader, m_pkPass2) == 0x8c);
static_assert(offsetof(Lighting30Shader, spTexEffectVConstantMap) == 0x70);
static_assert(offsetof(ShadowLightShader, spTexEffectVConstantMap) == 0x80);

namespace {
using Part = NiSkinPartition::Partition;
template<class T> struct Shelf {
    alignas(T) unsigned char data[sizeof(T)]{};
    T* get(void** table = nullptr) {
        if (table)
            std::memcpy(data, &table, sizeof(table));
        return reinterpret_cast<T*>(data);
    }
};
Shelf<NiDX9Renderer> renderer;
Shelf<NiD3DPass> pass;
Shelf<NiD3DVertexShader> program;
Shelf<NiSkinInstance> skin;
Shelf<NiTransform> world;
Shelf<NiBound> bound;
Shelf<Part> part;
Shelf<Entry> cached, named;
Shelf<NiD3DShaderConstantMap> effect, normal;
unsigned short palette[]{4, 0, 2};
float matrices[5 * 16]{};
unsigned calculated, lookedUp, uploaded, expectedRows;
Entry* expectedEntry;

Entry* __fastcall lookup(NiD3DShaderConstantMap* self, void*, const char* name)
{
    assert(self == effect.get() && std::strcmp(name, "BoneMatrix3") == 0);
    assert(calculated == 1 && !uploaded && !lookedUp);
    ++lookedUp;
    return named.get();
}

bool __fastcall upload(NiD3DVertexShader* self, void*, Entry* entry, void* data,
                       unsigned count, unsigned rows, unsigned short* order)
{
    assert(calculated == 1 && !uploaded && self == program.get());
    assert(entry == expectedEntry && data == matrices);
    assert(rows == expectedRows && count == 3 && order == palette);
    ++uploaded;
    return false; // PC ignores the program's return value.
}

template<class Shader>
void check(Shader* shader, unsigned rows, Entry* entry, Part* mesh = part.get(),
           NiSkinInstance* instance = skin.get())
{
    calculated = lookedUp = uploaded = 0;
    expectedRows = rows;
    expectedEntry = entry;
    skin.get()->m_uiRegisterRows = 0;
    skin.get()->m_pBoneMatrices = nullptr;
    unsigned result;
    if constexpr (std::is_same_v<Shader, ShadowLightShader>) {
        result = shader->SetupBoneMatrices(nullptr, instance, mesh, nullptr, nullptr, nullptr,
                                           *world.get(), *bound.get());
    } else {
        result = shader->Shader::SetupTransformationsAlt(nullptr, instance, mesh, nullptr, nullptr,
                                                         nullptr, *world.get(), *bound.get());
    }
    assert(result == 0 && calculated == (rows != 0) && calculated == uploaded);
    assert(lookedUp == (entry == named.get()));
}
}

void NiDX9Renderer::CalculateBoneMatrices(NiSkinInstance* input, const NiTransform& transform,
                                         bool transpose, unsigned rows, bool palettized)
{
    assert(this == renderer.get() && input == skin.get() && &transform == world.get());
    assert(!transpose && rows == 3 && palettized && !calculated && !uploaded && !lookedUp);
    ++calculated;
    // Deliberately distinguish consumers of the post-call row count from
    // those with a literal 3. A normal three-row update never differs.
    input->m_uiRegisterRows = 4;
    input->m_pBoneMatrices = matrices;
}

int main()
{
    void* shaderSlots[31]{};
    shaderSlots[30] = reinterpret_cast<void*>(&upload);
    void* mapSlots[29]{};
    mapSlots[28] = reinterpret_cast<void*>(&lookup);
    DAT_011f9508 = renderer.get();
    DAT_0126f74c = pass.get();
    pass.get()->m_spVertexShader.m_pObject = program.get(shaderSlots);
    part.get()->m_usBones = 3;
    part.get()->m_pusBones = palette;

    Shelf<BSShaderNoLighting> noLight;
    auto* n = noLight.get();
    n->m_uiCurrentPass = 2;
    n->m_pShaderConstantMapEntry5 = cached.get();
    check(n, 0, nullptr, nullptr);
    check(n, 4, cached.get());

    Shelf<GeometryDecalShader> decal;
    auto* d = decal.get();
    check(d, 0, nullptr);
    d->m_pkPass2.m_pObject = cached.get();
    check(d, 0, nullptr, nullptr);
    check(d, 0, nullptr, part.get(), nullptr);
    check(d, 3, cached.get());
    d->m_uiCurrentPass = 1;
    check(d, 0, nullptr);

    Shelf<Lighting30Shader> lighting;
    Shelf<ShadowLightShader> shadow;
    auto* l = lighting.get();
    auto* s = shadow.get();
    auto* map = effect.get(mapSlots);
    l->spTexEffectVConstantMap.m_pObject = s->spTexEffectVConstantMap.m_pObject = map;
    l->m_spVertexConstantMap.m_pObject = s->m_spSecondShaderConstantMap.m_pObject = normal.get();
    check(l, 0, nullptr);
    check(s, 0, nullptr);
    auto& v = Lighting30::vertexEntries[4].m_pObject;
    auto& w = BSBatchPass::vertexConstants[10].m_pObject;
    v = w = cached.get();
    v->m_bEnabled = 0x100;
    check(l, 0, nullptr);
    check(s, 0, nullptr);
    v->m_bEnabled = 0x101;
    check(l, 4, v);
    check(s, 3, w);
    l->m_uiCurrentPass = s->m_uiCurrentPass = 1;
    check(l, 0, nullptr);
    check(s, 0, nullptr);
    v = w = nullptr;
    l->m_spVertexConstantMap.m_pObject = s->m_spSecondShaderConstantMap.m_pObject = map;
    check(l, 0, nullptr);
    check(s, 3, named.get());
    l->m_uiCurrentPass = s->m_uiCurrentPass = 0;
    check(l, 0, nullptr, nullptr);
    check(l, 4, named.get());
    check(s, 3, named.get());
    std::puts("PASS Win32 skin shader bindings: pass gates, entry lookup, matrix rows and palette");
}
