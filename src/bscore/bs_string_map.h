#pragma once

#include "../../include/NiTMapItem.h"
#include "../../include/NiTPointerAllocator.h"

// The PC folds several instantiations of GetAt (00a1e380) together.
// A text key must not be passed as the thread ID of Core's scratch map.
// Layout and virtual slots follow NiTStringPointerMap, including m_bCopy.
template<class Value> class BSStringMap
{
public:
    using Entry = NiTMapItem<const char*, Value>;
    explicit BSStringMap(unsigned bucketCount);
    BSStringMap(const BSStringMap&) = delete;
    BSStringMap& operator=(const BSStringMap&) = delete;
    virtual ~BSStringMap();
    virtual unsigned KeyToHashIndex(const char* key) const;
    virtual bool IsKeysEqual(const char* a, const char* b) const;
    virtual void SetValue(Entry* entry, const char* key, Value value);
    virtual void ClearValue(Entry* entry);
    virtual Entry* NewItem();
    virtual void DeleteItem(Entry* entry);

    bool GetAt(const char* key, Value& result) const;
    void SetAt(const char* key, Value value);
    bool RemoveAt(const char* key);
    void RemoveAll();
    Entry* GetFirstPos() const;
    void GetNext(Entry*& pos, const char*& key, Value& value) const;
    unsigned GetCount() const { return count.size; }

protected:
    unsigned bucketCount;
    Entry** buckets;
    struct Count : NiTPointerAllocator<unsigned> { unsigned size; } count;
    bool copyKeys;
};

static_assert(sizeof(BSStringMap<int>) == (sizeof(void*) == 4 ? 20 : 32), "PC string map");
static_assert(sizeof(BSStringMap<int>::Entry) == 3 * sizeof(void*), "pooled map item");
