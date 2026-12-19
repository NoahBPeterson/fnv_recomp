// Compile and run on x86 and x64. These doubles cover the stack's external
// clock, heap and deferred-scene services without booting the audio manager.
#include "fnv_audio_message.h"
#include <cassert>
#include <cstdlib>

struct NiRefObject
{
    unsigned refs = 1;
    void IncRefCount() { ++refs; }
    void DecRefCount() { assert(refs); --refs; }
};
class NiAVObject : public NiRefObject {};

static unsigned retained = 0;
static unsigned liveAllocations = 0;
static std::uint32_t tick = 0;

void NiObjectGarbage_Add(NiRefObject* object)
{
    assert(object->refs >= 2);
    ++retained;
    object->IncRefCount();
}
static std::uint32_t GetTickCount() { return tick; }

#define FNV_AUDIO_MESSAGE_SMOKE
#include "fnv_audio_message.inl"
#include "fnv_audio_message_stack.inl"

namespace FnvMemory {
void* Allocate(size_t bytes, size_t alignment) noexcept
{
    assert(bytes == sizeof(SoundMessageRecord));
    assert(alignment == alignof(SoundMessageRecord));
    auto* memory = std::malloc(bytes);
    if (memory)
        ++liveAllocations;
    return memory;
}
void Free(void* memory) noexcept
{
    if (memory)
    {
        assert(liveAllocations);
        --liveAllocations;
        std::free(memory);
    }
}
}

int main()
{
    AudioMessageStack stack;
    assert(stack.Pop() == nullptr);
    stack.bBottomless = true;
    tick = 42;
    auto* first = stack.Pop();
    auto* second = stack.Pop();
    assert(first && second && first != second);
    assert(liveAllocations == 2 && stack.iTimeLastAllocated == tick);
    assert(first->GetArgument2() == 0 && first->GetObject() == nullptr);

    NiAVObject scene;
    first->SetObject(&scene);
    first->SetArgument2(reinterpret_cast<std::uintptr_t>(&scene));
    assert(reinterpret_cast<NiAVObject*>(first->GetArgument2()) == &scene);
    assert(scene.refs == 2);
    stack.Push(first);
    stack.Push(second);
    assert(stack.iCount == 2 && second->Next() == first);
    assert(stack.Pop() == second && second->GetArgument2() == 0);
    assert(stack.Pop() == first && first->GetArgument2() == 0);
    assert(first->GetObject() == &scene && scene.refs == 2);
    stack.Push(first);
    stack.Push(second);
    stack.Clear();
    assert(!stack.pTop && !stack.iCount && !liveAllocations);
    assert(retained == 1 && scene.refs == 2);
    scene.DecRefCount();
    assert(scene.refs == 1);

    // Retail only trims a long bottomless stack after idle time.
    for (unsigned i = 0; i < 513; ++i)
    {
        auto* item = SoundMessageRecord::Allocate();
        assert(item);
        stack.Push(item);
    }
    tick += 1001;
    auto* extra = SoundMessageRecord::Allocate();
    assert(extra);
    stack.Push(extra);
    assert(stack.iCount == 513 && liveAllocations == 513);
    stack.Clear();
    assert(!liveAllocations);
}
