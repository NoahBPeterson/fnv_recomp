#pragma once

// PC bhkWorld: five independently allocated arrays (00c69010). The limits
// are numbers of entries, not byte sizes or per-frame update budgets.
namespace FnvPhysics {
constexpr unsigned Entities = 3000, Phantoms = 200, Actions = 100, Constraints = 200;

inline bool Moving(const float* velocity)
{
    for (int i = 0; i < 3; ++i)
        if (!(velocity[i] >= -0.001f && velocity[i] <= 0.001f))
            return true;
    return false;
}

template<class T, unsigned Capacity>
struct Queue
{
    T** entries = new T*[Capacity]();
    unsigned count = 0;

    Queue() = default;
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue() { delete[] entries; }

    void Clamp() { if (count > Capacity) count = Capacity; }

    // Each non-null queue entry has a reference independent of the world's.
    // Release rejected entries too, then clear the slots for the next batch.
    template<class Visit>
    void Consume(Visit visit)
    {
        Clamp();
        const auto end = count;
        for (unsigned i = 0; i < end; ++i)
            if (auto* entry = entries[i])
            {
                visit(entry);
                entry->removeReference();
                entries[i] = nullptr;
            }
        count = 0;
    }
};

// 00c68a40 / 00c6b540 / 00c6ae70. A partial flush consumes the tail,
// leaving the prefix in place for a later frame. The flag is shared by worlds.
template<class T, class Submit>
void Flush(Queue<T, Entities>& pending, bool partial, unsigned budget,
           unsigned char& spent, Submit submit)
{
    if (!pending.count || (partial && spent))
        return;
    pending.Clamp();
    const unsigned n = partial && pending.count > budget ? budget : pending.count;
    const unsigned first = pending.count - n;
    submit(pending.entries + first, n);
    pending.count = first;
    if (partial)
        spent = 1;
}

template<class T, class Submit, class Finish>
void StopAdds(unsigned& depth, Queue<T, Entities>& pending, bool partial,
              unsigned budget, unsigned char& spent, Submit submit, Finish finish)
{
    if (!depth)
    {
        if (!partial)
            Flush(pending, false, budget, spent, submit);
        return;
    }
    if (--depth)
        return;
    Flush(pending, partial, budget, spent, submit);
    // Unlike an unpaired flush, the outer stop runs these even on an empty
    // queue or when this frame's entity budget has already been consumed.
    finish();
}

template<class Constraint>
bool Ready(Constraint& item)
{
    return !item.m_owner &&
           (!item.m_entities[0] || item.m_entities[0]->m_simulationIsland) &&
           (!item.m_entities[1] || item.m_entities[1]->m_simulationIsland);
}
}
