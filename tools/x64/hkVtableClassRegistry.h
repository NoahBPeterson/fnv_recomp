#pragma once

#include "hkArrayBase.h"
#include "hkReferencedObject.h"
#include "hkSingleton.h"

#include <unordered_map>

class hkClass;

class hkVtableClassRegistry : public hkReferencedObject, public hkSingleton<hkVtableClassRegistry> {
public:
    virtual void RegisterVtable(const void* table, const hkClass*);
    virtual const hkClass* GetClassFromVirtualInstance(const void*) const;
    virtual void GetClasses(hkArrayBase<const hkClass*>&) const;
    void SwapEntries(hkVtableClassRegistry& other) noexcept { classes_.swap(other.classes_); }

private:
    std::unordered_map<const void*, const hkClass*> classes_;
};
