// Directly exercise the production provider. Only boundary callbacks are recorded.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "NiD3DShaderState.inl"
#include "shader_state_bodies.inl"

static_assert(offsetof(NiD3DPass, m_spPixelShader) == 0x44);
static_assert(offsetof(NiD3DPass, m_spVertexShader) == 0x5c);

namespace {
template<class T> struct Shelf {
    alignas(T) unsigned char bytes[sizeof(T)]{};
    T* get(void** slots = nullptr) {
        if (slots)
            std::memcpy(bytes, &slots, sizeof(slots));
        return reinterpret_cast<T*>(bytes);
    }
};
Shelf<NiD3DShader> instance;
Shelf<NiD3DShaderDeclaration> first, second;
Shelf<NiD3DPass> pass;
Shelf<NiD3DPixelShader> pixel;
Shelf<NiD3DVertexShader> vertex;
unsigned releases, unloads;

void __fastcall release(NiRefObject* old, void*)
{
    assert(old->m_uiRefCount == 0);
    assert(instance.get()->m_spShaderDecl.m_pObject == old);
    assert(old == (releases ? second.get() : first.get()));
    assert(!second.get()->m_uiRefCount);
    ++releases;
}

void __fastcall unloadPixel(NiD3DPixelShader* self, void*)
{
    assert(self == pixel.get() && !unloads && instance.get()->m_bInitialized);
    unloads = 1;
}
void __fastcall unloadVertex(NiD3DVertexShader* self, void*)
{
    assert(self == vertex.get() && instance.get()->m_bInitialized);
    unloads = unloads * 10 + 2;
}
}

int main()
{
    void* declarations[2]{nullptr, reinterpret_cast<void*>(&release)};
    auto* a = first.get(declarations);
    auto* b = second.get(declarations);
    auto* s = instance.get();
    static_assert(offsetof(NiD3DShaderInterface, m_bIsBestImplementation) == 0x20);
    static_assert(sizeof(NiD3DShaderInterface) == 0x24);
    auto before = instance;
    for (bool best : {true, true, false}) {
        s->NiD3DShaderInterface::SetIsBest(best);
        assert(s->NiD3DShaderInterface::IsShaderEnabled() == best);
        before.bytes[0x20] = static_cast<unsigned char>(best);
        assert(!std::memcmp(instance.bytes, before.bytes, sizeof(instance.bytes)));
    }
    s->NiD3DShaderInterface::UseShaderDeclaration(a);
    assert(!s->NiD3DShaderInterface::SelectVertexDeclaration() && !a->m_uiRefCount);
    s->NiD3DShader::UseShaderDeclaration(a);
    assert(s->NiD3DShader::SelectVertexDeclaration() == a && a->m_uiRefCount == 1);
    s->NiD3DShader::UseShaderDeclaration(a);
    assert(!releases && a->m_uiRefCount == 1);
    s->NiD3DShader::UseShaderDeclaration(b);
    assert(releases == 1 && !a->m_uiRefCount && b->m_uiRefCount == 1);
    s->NiD3DShader::UseShaderDeclaration(nullptr);
    assert(releases == 2 && !s->NiD3DShader::SelectVertexDeclaration());
    b->m_uiRefCount = 1;
    s->NiD3DShader::UseShaderDeclaration(b);
    assert(b->m_uiRefCount == 2);
    s->NiD3DShader::UseShaderDeclaration(nullptr);
    assert(b->m_uiRefCount == 1 && releases == 2);
    s->m_bInitialized = true;
    s->NiD3DShaderInterface::UnloadShader();
    assert(s->m_bInitialized);
    s->NiD3DShader::UnloadShader();
    assert(!s->m_bInitialized && !unloads);

    void* ps[34]{}, *vs[40]{};
    ps[33] = reinterpret_cast<void*>(&unloadPixel);
    vs[39] = reinterpret_cast<void*>(&unloadVertex);
    DAT_0126f74c = pass.get();
    for (unsigned mask = 0; mask != 4; ++mask) {
        pass.get()->m_spPixelShader.m_pObject = mask & 1 ? pixel.get(ps) : nullptr;
        pass.get()->m_spVertexShader.m_pObject = mask & 2 ? vertex.get(vs) : nullptr;
        assert(!s->NiD3DShaderInterface::IsShaderAvailable());
        assert(s->NiD3DShader::IsShaderAvailable() == !!(mask & 2));
        assert(!s->NiD3DShaderInterface::CanRenderGeometry());
        assert(s->NiD3DShader::CanRenderGeometry() == !!(mask & 2));
        assert(!s->NiD3DShaderInterface::IsShaderSupported());
        assert(s->NiD3DShader::IsShaderSupported() == !!(mask & 1));
        assert(!s->NiD3DShaderInterface::IsShaderValid());
        assert(s->NiD3DShader::IsShaderValid() == !!(mask & 1));
        for (unsigned fragment = 0; fragment != 2; ++fragment) {
            unloads = 0;
            s->m_bInitialized = true;
            if (fragment)
                NiDX9FragmentShader_DestroyRendererData(s, nullptr);
            else
                s->NiD3DShader::UnloadShader();
            assert(unloads == (mask == 3 ? 12 : mask));
            assert(!s->m_bInitialized && DAT_0126f74c == pass.get());
        }
    }
    std::puts("PASS Win32 shader declaration ownership, program presence and unload order");
}
