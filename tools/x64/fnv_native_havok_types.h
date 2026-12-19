#pragma once

#include "hkArrayBase.h"
#include "hkReferencedObject.h"
#include "hkSingleton.h"

#include <cstddef>
#include <string>
#include <typeinfo>
#include <unordered_map>

class hkClass;
class hkVtableClassRegistry;

// PC hkTypeInfo prefix verified at 0x011B0CE0 and in the CRT initializers.
// Function pointers, addresses, and object sizes are for the compiled ABI.
struct hkTypeInfo {
    const char* name;
    void (*finish)(void*, int);
    void (*cleanup)(void*);
    const void* vtable;
    const std::type_info* rtti;
    int objectSize;
};

class hkClassNameRegistry : public hkReferencedObject, public hkSingleton<hkClassNameRegistry> {
public:
    explicit hkClassNameRegistry(const char* name = "Havok-7.1.0-r1");
    virtual const char* GetName() const;
    virtual const hkClass* GetClassByName(const char*) const;
    virtual void GetClasses(hkArrayBase<const hkClass*>&) const;
    virtual void SetName(const char*);
    virtual void RegisterClass(const hkClass*, const char* alias);
    virtual void RegisterList(const hkClass* const* nullTerminatedClasses);
    virtual void Merge(const hkClassNameRegistry&);
    virtual void MergeNamed(const hkClassNameRegistry&);

private:
    friend class hkNativeBuiltinTypeRegistry;
    std::string name_;
    std::unordered_map<std::string, const hkClass*> classes_;
};

class hkTypeInfoRegistry : public hkReferencedObject, public hkSingleton<hkTypeInfoRegistry> {
public:
    hkTypeInfoRegistry();
    virtual void RegisterType(const hkTypeInfo*);
    virtual const hkTypeInfo* FinishLoadedObject(void* storage, const char* className) const;
    virtual const hkTypeInfo* CleanupLoadedObject(void* storage, const char* className) const;
    virtual void Merge(const hkTypeInfoRegistry&);
    virtual const hkTypeInfo* GetTypeInfo(const char*) const;

private:
    friend class hkNativeBuiltinTypeRegistry;
    std::unordered_map<std::string, const hkTypeInfo*> types_;
    int finishing_ = 1; // PC constructor at 0x00DB7A20.
};

namespace FnvHavok {
struct ReflectionCatalog {
    const hkClass* const* classes;
    std::size_t classCount;
    const hkTypeInfo* const* types;
    std::size_t typeCount;
};

// This includes only ABI-checked class/type records for this build.
ReflectionCatalog BaseObjectReflection() noexcept;

// Full catalog from native game class descriptors and finish/cleanup
// callbacks (retail tables 0x010D59B8 and 0x010D5430). Keep this a real link
// dependency until every required record has a native provider.
ReflectionCatalog RetailGameReflection();
inline constexpr std::size_t RetailClassCount = 405;
inline constexpr std::size_t RetailTypeCount = 352;

hkReferencedObject* CreateTypeInfoRegistry();
void PublishTypeInfoRegistry(hkReferencedObject*) noexcept;
hkReferencedObject* CreateDefaultClassNameRegistry();
void PublishDefaultClassNameRegistry(hkReferencedObject*) noexcept;
hkReferencedObject* CreateBuiltinTypeRegistry(const ReflectionCatalog&);
void PublishBuiltinTypeRegistry(hkReferencedObject*) noexcept;
}
