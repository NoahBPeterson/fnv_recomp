// Same accumulator owners, NiPointer, NiRefObject and NiMemObject lifetime as
// the game. No graphics object tree or device is needed to test the two slots.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires a Win32 build with assertions enabled
#endif
#include <cassert>
#include <cstdio>
#include "fnv_x64.h"
#include "fnv_native_allocator.h"
#include "fnv_native_nirefobject.inl"
#include "NiPointer.h"

class NiAccumulator : public NiRefObject {};
class BSShaderAccumulator : public NiAccumulator {};
static unsigned releases;
static void* finalAllocation;

// The manager's static NiPointer is initialized after this observer in the
// same translation unit. Check its actual shutdown destructor, not a copy.
static struct ExitObserver
{
    ~ExitObserver()
    {
        assert(finalAllocation && !FnvMemory::Size(finalAllocation));
        assert(releases == 7 && NiRefObject::ms_lObjectCount == 0);
        std::puts("Win32 active accumulator: independent owners, swaps, both reset orders and static cleanup passed");
    }
} observer;

#include "active_accumulator.inl"
static_assert(offsetof(NiRenderer, m_spAccum) == 0x8);
static_assert(sizeof(s_activeAccumulator) == 4);

class Recorder final : public BSShaderAccumulator
{
public:
    // If this is the final reference, the old slot must still contain us at
    // destruction and its replacement must not have been retained yet.
    NiRenderer* renderer = nullptr;
    BSShaderAccumulator* replacement = nullptr;
    bool shutdown = false;
    ~Recorder() override
    {
        assert(GetRefCount() == 0);
        if (shutdown)
            assert(this == finalAllocation);
        else if (renderer)
            assert(renderer->GetAccumulator() == this);
        else
            assert(BSShaderManager::GetAccumulator() == this);
        if (replacement)
            assert(replacement->GetRefCount() == 0);
        ++releases;
    }
};

static void CheckShared(NiRenderer& renderer, bool managerFirst)
{
    auto* item = new Recorder;
    unsigned before = releases;
    assert(item->GetRefCount() == 0);
    if (managerFirst)
    {
        BSShaderManager::SetAccumulator(item);
        assert(item->GetRefCount() == 1 && !renderer.GetAccumulator());
        renderer.SetAccumulator(item);
    }
    else
    {
        renderer.SetAccumulator(item);
        assert(item->GetRefCount() == 1 && !BSShaderManager::GetAccumulator());
        BSShaderManager::SetAccumulator(item);
    }
    for (int i = 0; i < 3; ++i)
    {
        assert(BSShaderManager::GetAccumulator() == item && renderer.GetAccumulator() == item);
        assert(item->GetRefCount() == 2);
        renderer.SetAccumulator(item);
        BSShaderManager::SetAccumulator(item);
        assert(item->GetRefCount() == 2 && releases == before);
    }
    if (managerFirst)
    {
        item->renderer = &renderer;
        BSShaderManager::SetAccumulator(nullptr);
        assert(!BSShaderManager::GetAccumulator() && renderer.GetAccumulator() == item);
        assert(item->GetRefCount() == 1);
        renderer.SetAccumulator(nullptr);
    }
    else
    {
        renderer.SetAccumulator(nullptr);
        assert(!renderer.GetAccumulator() && BSShaderManager::GetAccumulator() == item);
        assert(item->GetRefCount() == 1);
        BSShaderManager::SetAccumulator(nullptr);
    }
    renderer.SetAccumulator(nullptr);
    BSShaderManager::SetAccumulator(nullptr);
    assert(!FnvMemory::Size(item) && releases == before + 1);
}

static void CheckSwaps(NiRenderer& renderer)
{
    auto* managerOld = new Recorder;
    auto* rendererOld = new Recorder;
    auto* managerNew = new Recorder;
    auto* rendererNew = new Recorder;
    managerOld->replacement = managerNew;
    rendererOld->replacement = rendererNew;
    rendererOld->renderer = rendererNew->renderer = &renderer;
    BSShaderManager::SetAccumulator(managerOld);
    renderer.SetAccumulator(rendererOld);
    // Sole-owner self assignments catch release-then-reacquire errors.
    BSShaderManager::SetAccumulator(managerOld);
    renderer.SetAccumulator(rendererOld);
    assert(managerOld->GetRefCount() == 1 && rendererOld->GetRefCount() == 1);
    BSShaderManager::SetAccumulator(managerNew);
    assert(!FnvMemory::Size(managerOld) && managerNew->GetRefCount() == 1);
    assert(renderer.GetAccumulator() == rendererOld && rendererOld->GetRefCount() == 1);
    renderer.SetAccumulator(rendererNew);
    assert(!FnvMemory::Size(rendererOld) && rendererNew->GetRefCount() == 1);
    assert(BSShaderManager::GetAccumulator() == managerNew && managerNew->GetRefCount() == 1);
    renderer.SetAccumulator(managerNew);
    assert(!FnvMemory::Size(rendererNew) && managerNew->GetRefCount() == 2);
    renderer.SetAccumulator(nullptr);
    assert(managerNew->GetRefCount() == 1);
    BSShaderManager::SetAccumulator(nullptr);
    assert(!FnvMemory::Size(managerNew));
}

int main()
{
    assert(FnvMemory::Initialize());
    assert(!BSShaderManager::GetAccumulator() && NiRefObject::ms_lObjectCount == 0);
    {
        NiRenderer renderer{};
        assert(!renderer.GetAccumulator());
        CheckShared(renderer, true);
        CheckShared(renderer, false);
        CheckSwaps(renderer);
        assert(!renderer.GetAccumulator() && !BSShaderManager::GetAccumulator());
    }
    assert(releases == 6 && NiRefObject::ms_lObjectCount == 0);
    auto* finalOwner = new Recorder;
    finalOwner->shutdown = true;
    finalAllocation = finalOwner;
    BSShaderManager::SetAccumulator(finalOwner);
    assert(finalOwner->GetRefCount() == 1 && NiRefObject::ms_lObjectCount == 1);
}
