// Included only by the audio definitions unit on the native build.
#include "fnv_audio_message.h"
#include "fnv_native_allocator.h"
#ifndef FNV_AUDIO_MESSAGE_SMOKE
#include "NiAVObject.h"
#endif

#include <cstring>
#include <new>

void __cdecl NiObjectGarbage_Add(NiRefObject*);

SoundMessageRecord::SoundMessageRecord(const SoundMessageRecord& other)
{
    *this = other;
}

SoundMessageRecord& SoundMessageRecord::operator=(const SoundMessageRecord& other)
{
    if (this != &other)
    {
        type = other.type;
        id = other.id;
        argument1 = other.argument1;
        argument2 = other.argument2;
        SetObject(other.GetObject());
        std::memcpy(vector, other.vector, sizeof(vector));
    }
    return *this;
}

std::uint16_t SoundMessageRecord::GetShort(unsigned index) const
{
    std::uint16_t result;
    std::memcpy(&result, reinterpret_cast<const unsigned char*>(vector) + index * sizeof(result),
                sizeof(result));
    return result;
}

void SoundMessageRecord::SetObject(NiAVObject* value)
{
    if (sceneObject == value)
        return;
    if (value)
        value->NiRefObject::IncRefCount();
    auto* previous = sceneObject;
    sceneObject = value;
    if (previous)
        previous->NiRefObject::DecRefCount();
}

// PC 0x00ae86d0: queue the scene reference, then release our ownership.
SoundMessageRecord::~SoundMessageRecord()
{
    if (sceneObject)
    {
        NiObjectGarbage_Add(sceneObject);
        sceneObject->NiRefObject::DecRefCount();
    }
}

SoundMessageRecord* SoundMessageRecord::Allocate() noexcept
{
    auto* memory = FnvMemory::Allocate(sizeof(SoundMessageRecord), alignof(SoundMessageRecord));
    return memory ? ::new (memory) SoundMessageRecord : nullptr;
}

void SoundMessageRecord::operator delete(void* memory) noexcept
{
    FnvMemory::Free(memory);
}
