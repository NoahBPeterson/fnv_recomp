#pragma once

#include <cstddef>
#include <cstdint>
#include "NiPoint3.h"

class NiAVObject;

#pragma pack(push, 8)
class SoundMessageRecord
{
public:
    // PC +0x0c carries the fourth argument while a message is active.
    // A free/garbage stack borrows that same slot for its next link.
    std::uint32_t type = 0;
    std::int32_t id = 0;
    std::int32_t argument1 = 0;
    std::uintptr_t argument2 = 0;
    NiAVObject* sceneObject = nullptr; // owned reference; change via SetObject
    float vector[3]{};

    SoundMessageRecord() = default;
    SoundMessageRecord(const SoundMessageRecord&);
    SoundMessageRecord& operator=(const SoundMessageRecord&);
    ~SoundMessageRecord();
    static SoundMessageRecord* Allocate() noexcept;
    static void operator delete(void* memory) noexcept;

    std::uint32_t GetType() const { return type; }
    std::int32_t GetID() const { return id; }
    std::int32_t GetArgument1() const { return argument1; }
    std::uintptr_t GetArgument2() const { return argument2; }
    void SetArgument1(std::int32_t value) { argument1 = value; }
    void SetArgument2(std::uintptr_t value) { argument2 = value; }
    void SetObject(NiAVObject* value);
    NiAVObject* GetObject() const { return sceneObject; }
    SoundMessageRecord* Next() const { return reinterpret_cast<SoundMessageRecord*>(argument2); }
    void SetNext(SoundMessageRecord* next) { argument2 = reinterpret_cast<std::uintptr_t>(next); }
    std::uint16_t GetShort(unsigned index) const;
    NiPoint3 GetAudioPosition() const
    {
        NiPoint3 result;
        result.x = vector[0];
        result.y = vector[1];
        result.z = vector[2];
        return result;
    }
};

struct AudioMessageStack
{
    std::uint32_t iCount = 0;
    bool bBottomless = false;
    SoundMessageRecord* pTop = nullptr;
    std::uint32_t iTimeLastAllocated = 0;

    AudioMessageStack() = default;
    AudioMessageStack(const AudioMessageStack&) = delete;
    AudioMessageStack& operator=(const AudioMessageStack&) = delete;
    ~AudioMessageStack();
    void Push(SoundMessageRecord*);
    SoundMessageRecord* Pop();
    void Clear();
};
#pragma pack(pop)

static_assert(sizeof(std::uintptr_t) == sizeof(void*));
static_assert(offsetof(SoundMessageRecord, argument2) == (sizeof(void*) == 4 ? 0x0c : 0x10));
static_assert(offsetof(SoundMessageRecord, sceneObject) == (sizeof(void*) == 4 ? 0x10 : 0x18));
static_assert(offsetof(SoundMessageRecord, vector) == (sizeof(void*) == 4 ? 0x14 : 0x20));
static_assert(sizeof(SoundMessageRecord) == (sizeof(void*) == 4 ? 0x20 : 0x30));
static_assert(offsetof(AudioMessageStack, iCount) == 0);
static_assert(offsetof(AudioMessageStack, bBottomless) == 4);
static_assert(offsetof(AudioMessageStack, pTop) == 8);
static_assert(offsetof(AudioMessageStack, iTimeLastAllocated) == 8 + sizeof(void*));
static_assert(sizeof(AudioMessageStack) == (sizeof(void*) == 4 ? 16 : 24));
