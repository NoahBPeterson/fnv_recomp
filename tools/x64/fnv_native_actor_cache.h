#pragma once
#include <algorithm>
#include <iterator>

namespace FnvAI {
// 0096e3c0, 0096e570, 0096e6f0. Caller owns the list lock. The distance
// comparator used when sorting is distinct from the physics LOD predicate
// used when inserting. Keep the original Shell-sort tie behavior.
template<class Cache>
void ClearCloseActors(Cache& cache) {
    std::fill(std::begin(cache.m_apActorCache), std::end(cache.m_apActorCache), nullptr);
    cache.m_iActorCount = 0;
}

template<class Cache, class ActorType, class Closer>
void InsertCloseActor(Cache& cache, ActorType* actor, int limit, Closer closer) {
    auto& entries = cache.m_apActorCache;
    auto& count = cache.m_iActorCount;
    limit = (std::min)(limit, static_cast<int>(std::size(entries)));
    if (!actor || limit <= 0 || std::find(entries, entries + count, actor) != entries + count)
        return;
    int at = 0;
    while (at < count && !closer(entries[at]))
        ++at;
    if (at >= limit)
        return;
    if (count < limit)
        ++count;
    std::move_backward(entries + at, entries + count - 1, entries + count);
    entries[at] = actor;
}

template<class Cache, class ActorType>
void RemoveCloseActor(Cache& cache, ActorType* actor) {
    auto& entries = cache.m_apActorCache;
    auto& count = cache.m_iActorCount;
    auto* end = entries + count;
    auto* at = std::find(entries, end, actor);
    if (at != end) {
        std::move(at + 1, end, at);
        entries[--count] = nullptr;
    }
}

template<class Cache, class Compare>
void SortCloseActors(Cache& cache, int limit, Compare compare) {
    auto& entries = cache.m_apActorCache;
    auto& count = cache.m_iActorCount;
    int gap = 1;
    while (gap <= (count - 1) / 9)
        gap = gap * 3 + 1;
    for (; gap > 0; gap /= 3) {
        for (int i = gap; i < count; ++i) {
            auto* actor = entries[i];
            int j = i;
            while (j >= gap && compare(actor, entries[j - gap]) < 0) {
                entries[j] = entries[j - gap];
                j -= gap;
            }
            entries[j] = actor;
        }
    }
    while (count > (std::max)(0, limit))
        entries[--count] = nullptr;
}
}
