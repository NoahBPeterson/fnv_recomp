// Link the real listener and timer members from BSAudio.lib, not source copies.
#include "BSAudioListener.h"
#include "BSAudioSyncTimer.h"
#include "fnv_native_allocator.h"

#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

namespace {
class TestListener final : public BSAudioListener {
public:
    void vfn_4() override {}
    void vfn_8(NiPoint3*) override {}
    void vfn_14(NiPoint3*, NiPoint3*) override {}
    void vfn_20(NiPoint3*) override {}
};

void check_listener(unsigned flags)
{
    void* storage = FnvMemory::Allocate(sizeof(TestListener));
    assert(storage && FnvMemory::Size(storage) >= sizeof(TestListener));
    BSAudioListener* listener = new (storage) TestListener{};
    const auto offset = reinterpret_cast<unsigned char*>(&listener->iEvironmentType)
        - static_cast<unsigned char*>(storage);
    assert(offset == sizeof(void*) + 0x40);
    listener->SetListenerID(0x12345678);
    assert(listener->GetListenerID() == 0x12345678);
    listener->SetGain(0.5f);
    listener->SetRolloffFactor(0.25f);
    assert(listener->fGain == 0.5f && listener->fRolloffFactor == 0.25f);
    assert(&listener->GetPosition_00aeaad0() == &listener->ListenerPosition);
    assert(listener->GetFrontOrientation() == &listener->FrontOrientation);
    assert(&listener->GetTopOrientation() == &listener->TopOrientation);
    assert(listener->Destroy(flags) == storage);
    if (!(flags & 1)) {
        // The object lifetime ended; inspect only the retained storage.
        assert(FnvMemory::Size(storage) >= sizeof(TestListener));
        unsigned id;
        std::memcpy(&id, static_cast<unsigned char*>(storage) + offset, sizeof(id));
        assert(id == 0);
        FnvMemory::Free(storage);
    }
    assert(FnvMemory::Size(storage) == 0);
}
}

int main()
{
    static_assert(sizeof(BSAudioListener) == sizeof(void*) + 0x44 + (sizeof(void*) == 8 ? 4 : 0));
    assert(FnvMemory::Initialize());
    for (unsigned flags = 0; flags < 4; ++flags)
        check_listener(flags);
    BSAudioSyncTimer timer{17, 100, 1};
    timer.BSAudioSynchTimer_Update();
    assert(timer.m_uiValueAt00 == 17);
    const unsigned start = timer.m_uiValueAt04;
    timer.iFlags = 0;
    timer.BSAudioSynchTimer_Update();
    assert(timer.m_uiValueAt00 == 17 + (timer.m_uiValueAt04 - start));
    std::puts("BSAudio.lib: listener flags 0-3, allocator and timer passed");
}
