#pragma once
#include <list>
#include <utility>

namespace FnvStartup {
// PC 0x00b6d5e0/0x00b6da10: the five named pools own texture references.
// The general pool owns records; moving a record must not release its texture.
template<class Texture, class Ref>
class RenderTargetPool
{
public:
    struct Entry
    {
        Ref texture;
        int format, usage;
        unsigned flags;
        bool recent;
        int kind;
    };

    static int Bucket(int kind)
    {
        switch (kind)
        {
        case 43: return 0; // window environment map
        case 17: return 1; // water depth
        case 9:  return 2; // water reflection
        case 22: return 3; // canopy mask
        case 19: return 4; // water noise
        default: return -1;
        }
    }

    Texture* TakeNamed(int kind)
    {
        int i = Bucket(kind);
        if (i < 0 || available[i].empty())
            return nullptr;
        auto& from = available[i];
        auto& to = checkedOut[i];
        to.splice(to.begin(), from, from.begin());
        return to.front().m_pObject;
    }

    void Return(Texture* texture)
    {
        if (!texture)
            return;
        if (texture->iAliasedType >= 0)
        {
            int i = Bucket(texture->iAliasedType);
            if (i < 0)
                return;
            auto& from = checkedOut[i];
            auto& to = available[i];
            for (auto it = from.begin(); it != from.end(); ++it)
                if (it->m_pObject == texture)
                {
                    to.splice(to.begin(), from, it);
                    return;
                }
            // Precreation seeds each bucket before the first borrow.
            for (const auto& owner : to)
                if (owner.m_pObject == texture)
                    return;
            to.emplace_front(texture);
            return;
        }
        for (auto it = used.begin(); it != used.end(); ++it)
            if (it->texture.m_pObject == texture)
            {
                free.splice(free.end(), used, it);
                return;
            }
    }

    template<class Factory>
    Texture* Borrow(unsigned width, unsigned height, int format, int usage, unsigned flags,
                    int kind, Factory create)
    {
        for (auto it = free.begin(); it != free.end(); ++it)
        {
            auto* texture = it->texture.m_pObject;
            if (texture->GetWidth(0) != width || texture->GetHeight(0) != height ||
                it->format != format || it->usage != usage ||
                ((kind == 9 || kind == 22) && it->kind != kind) ||
                (it->flags | 0x22u) != (flags | 0x22u))
                continue;
            it->recent = true;
            used.splice(used.end(), free, it);
            return texture;
        }
        Ref owner(create());
        if (!owner.m_pObject)
            return nullptr;
        used.push_back({owner, format, usage, flags, true, kind});
        return owner.m_pObject;
    }

    // 0x00b6dd00. Untouched free entries expire after a grace frame.
    void Update(bool menuMode)
    {
        if (menuMode)
            return;
        for (auto it = free.begin(); it != free.end();)
            if (it->recent || (it->flags & 0x200))
            {
                it->recent = false;
                ++it;
            }
            else
                it = free.erase(it);
    }

    void Clear()
    {
        used.clear();
        free.clear();
        for (int i = 4; i >= 0; --i)
        {
            checkedOut[i].clear();
            available[i].clear();
        }
    }

private:
    std::list<Ref> available[5], checkedOut[5];
    std::list<Entry> free, used;
};
} // namespace FnvStartup
