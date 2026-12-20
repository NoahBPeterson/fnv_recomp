// Link the production BSMenu reporter and the standalone Gamebryo factory slot.
// Only the callback is a recorder; this does not construct a D3D factory.
#include "NiShaderFactory.h"
#include "NiShaderError.h"
#include <cassert>
#include <cstdio>
#include <cstring>

struct FactoryAccess : NiShaderFactory
{
    static void Publish(NiShaderFactory* factory) { ms_pShaderFactory = factory; }
};

static unsigned calls;
static unsigned __cdecl Record(const char* message, unsigned error, bool recoverable)
{
    ++calls;
    if (calls == 1)
    {
        assert(std::strcmp(message, "stage A: 0x80004005") == 0);
        assert(error == 7 && recoverable);
        return 0x71;
    }
    assert(std::strcmp(message, "compile failed") == 0);
    assert(error == 1 && !recoverable);
    return 0x42;
}

int main()
{
    assert(!NiShaderFactory::GetInstance());
    assert(!NiShaderFactory_ReportError(7, 1, "no factory"));
    alignas(NiShaderFactory) unsigned char storage[sizeof(NiShaderFactory)]{};
    auto factory = reinterpret_cast<NiShaderFactory*>(storage);
    FactoryAccess::Publish(factory);
    assert(NiShaderFactory::GetInstance() == factory);
    assert(!NiShaderFactory_ReportError(7, 1, "no callback"));
    factory->m_pfnErrorCallback = Record;
    assert(NiShaderFactory_ReportError(7, 1, "stage %s: 0x%08x", "A", 0x80004005u) == 0x71);
    assert(NiShaderFactory_ReportError(1, 0, "compile failed") == 0x42);
    FactoryAccess::Publish(nullptr);
    assert(!NiShaderFactory_ReportError(1, 0, "after shutdown"));
    assert(calls == 2);
    puts("PASS Win32 BSMenu + factory state: publication, missing callback, varargs, return, clear.");
}
