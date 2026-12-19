#include "fnv_native_form_lists.h"
#include "fnv_native_form_defaults.h"
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <cstring>

class TESTopic;
class TESTopicInfo;
class TESWorldSpace;

namespace {
template<class T>
T* Token(unsigned index)
{
    // Opaque references only. Distinguish equal low halves on Win64.
    const auto step = sizeof(void*) == 8 ? 0x100000000ull : 0x100ull;
    return reinterpret_cast<T*>(static_cast<uintptr_t>(0x123400u + step * index));
}

template<class T>
bool Ordered(BSSimpleList<T*>& head, std::initializer_list<unsigned> indices)
{
    auto* node = &head;
    if (indices.size() == 0)
        return head.IsEmpty();
    for (auto index : indices) {
        if (!node || node->GetItem() != Token<T>(index))
            return false;
        node = node->GetNext();
    }
    return !node;
}

bool CheckLists()
{
    BSSimpleList<TESTopicInfo*> info;
    for (unsigned i : {1u, 3u, 2u, 2u, 4u, 0u, 3u})
        FnvStartup::InsertByAddress(&info, Token<TESTopicInfo>(i));
    FnvStartup::InsertByAddress(&info, static_cast<TESTopicInfo*>(nullptr));
    if (!Ordered(info, {4, 3, 2, 1, 0}))
        return false;

    BSSimpleList<TESTopic*> topics;
    for (unsigned i : {2u, 3u, 1u, 1u, 0u, 2u})
        FnvStartup::InsertUnique(&topics, Token<TESTopic>(i), std::less<TESTopic*>{});
    if (!Ordered(topics, {0, 1, 2, 3}))
        return false;

    BSSimpleList<TESWorldSpace*> worlds;
    for (unsigned i : {1u, 2u, 3u}) {
        auto* world = Token<TESWorldSpace>(i);
        worlds.AddHead(world);
    }
    auto* current = Token<TESWorldSpace>(2);
    worlds.Remove(current);
    worlds.AddHead(current);
    worlds.Remove(Token<TESWorldSpace>(9));
    if (!Ordered(worlds, {2, 3, 1}))
        return false;
    worlds.Remove(current);
    worlds.Remove(Token<TESWorldSpace>(1));
    if (!Ordered(worlds, {3}))
        return false;
    worlds.Remove(Token<TESWorldSpace>(3));
    return Ordered(worlds, {});
}

bool CheckImageSpace()
{
    ImageSpaceModifierParameterData data;
    // Sentinels check the 6 words not touched by the retail InitDefaults.
    std::memset(&data, 0xa5, sizeof(data));
    FnvStartup::InitImageSpace(data);
    constexpr uint32_t expected[] = {
        0x3f000000,0x40e00000,0x3f800000,0x3f800000,0x3f800000,0x3f800000,0x40100000,0x3e666666,
        0x3f800000,0,0,0x3fc00000,0x3fc00000,0x3f800000,0xa5a5a5a5,
        0x3cf5c28f,0x3f333333,0x3e4ccccd,0x3f000000,0x3f000000,0x3ca3d70a,
        0x3e570a3d,0x3f000000,0x3f47ae14,0x40200000,0x3f800000,0x3f000000,0x3f800000,0x3f800000,
        0x3f800000,0x3f800000,0x3f800000,0,
        0xa5a5a5a5,0xa5a5a5a5,0xa5a5a5a5,0xa5a5a5a5,0xa5a5a5a5
    };
    static_assert(sizeof(expected) == sizeof(data));
    return !std::memcmp(expected, &data, sizeof(data));
}
}

int main()
{
    if (!CheckLists())
        return 1;
    if (!CheckImageSpace())
        return 2;
    std::printf("%zu-bit: topic insertion, world promotion, removal and image-space defaults passed.\n",
                sizeof(void*) * 8);
}
