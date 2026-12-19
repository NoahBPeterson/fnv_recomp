#pragma once
#include <memory>
#include <utility>

namespace FnvContact {
// PC BSSimpleList: an embedded head and next pointer. AddHead (005ae3d0)
// pushes the previous head down. RemoveHead (0063f7b0) precedes processing.
template<class Impact>
class Pending
{
    struct Link {
        std::unique_ptr<Impact> value;
        Link* next;
    } head{};

    std::unique_ptr<Impact> Pop()
    {
        auto result = std::move(head.value);
        if (auto* second = head.next) {
            head = std::move(*second);
            delete second;
        }
        return result;
    }
public:
    Pending() = default;
    Pending(const Pending&) = delete;
    Pending& operator=(const Pending&) = delete;
    ~Pending() { Clear(); }

    template<class... Args>
    void Push(Args&&... args)
    {
        auto value = std::make_unique<Impact>(std::forward<Args>(args)...);
        if (head.value)
            head.next = new Link{std::move(head.value), head.next};
        head.value = std::move(value);
    }
    void Clear()
    {
        while (head.value)
            Pop();
    }
    template<class Apply>
    void Drain(Apply apply)
    {
        while (head.value) {
            auto item = Pop();
            apply(*item);
        }
    }
};

// 00623cb0: these are ordered tests. The second biped part is consulted
// only when the first body is not itself on a biped layer.
inline bool Suppress(unsigned a, unsigned b)
{
    const auto biped = [](unsigned key) { return (key & 127) == 8 || (key & 127) == 29; };
    if ((a >> 16) == (b >> 16))
        return biped(a);
    const auto part = [](unsigned key) { return ((key >> 8) & 31) == 17; };
    return biped(a) ? part(a) : biped(b) && part(b);
}

inline bool Audible(float speed, float minimum)
{
    return speed >= minimum && speed >= 1.f;
}

// 006238b0: use the other body's mass. A stationary infinite-mass body
// reports zero, which the game's damage calculation replaces with 10000.
template<class Body, class Ref, class Mass, class Damage, class Store>
void StoreImpact(float speed, Body* body, Body* other, Ref* target, Ref* source,
                 Mass mass, Damage damage, Store store)
{
    if (!target || !body || !other || !(target->iFormFlags & 0x1000000u) ||
        (target->iFormFlags & 0x800000u) || target->IsProjectile() ||
        (source && source->IsProjectile()))
        return;
    const float value = mass(other);
    const float amount = damage(value == 0.f ? 10000.f : value, speed);
    if (amount > 0.f)
        store(body, amount, source);
}
}
