#pragma once

#include "../../include/NiTMapItem.h"

// Non-owning view of the PC maps with unsigned keys and pointer values.
// Keep the virtual destructor slot before the hash and comparison slots.
class BSUIntPointerMap
{
public:
    using Entry = NiTMapItem<unsigned int, void*>;
    virtual ~BSUIntPointerMap() = default;
    virtual unsigned int KeyToHashIndex(unsigned int key) const { return key % bucketCount; }
    virtual bool IsKeysEqual(unsigned int lhs, unsigned int rhs) const { return lhs == rhs; }

    unsigned int bucketCount = 0;
    Entry** buckets = nullptr;
    unsigned int count = 0;

    bool GetAt(unsigned int key, void*& value) const;
    Entry* GetFirstPos() const;
    void GetNext(Entry*& pos, unsigned int& key, void*& value) const;

    template<class T> bool GetAt(unsigned int key, T*& value) const
    {
        void* result;
        if (!GetAt(key, result))
            return false;
        value = static_cast<T*>(result);
        return true;
    }
};
