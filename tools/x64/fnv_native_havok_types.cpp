#include "fnv_native_havok_types.h"
#include "fnv_native_havok_ref.h"
#include "hkClass.h"
#include "hkClassMember.h"
#include "hkMemoryRouter.h"
#include "hkVtableClassRegistry.h"

#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <unordered_set>

template<> hkSingleton<hkClassNameRegistry>::hkSingleton() = default;
template<> hkClassNameRegistry* hkSingleton<hkClassNameRegistry>::s_instance = nullptr;
template<> hkSingleton<hkTypeInfoRegistry>::hkSingleton() = default;
template<> hkTypeInfoRegistry* hkSingleton<hkTypeInfoRegistry>::s_instance = nullptr;

hkClassNameRegistry* DAT_01269b14 = nullptr;
hkTypeInfoRegistry* DAT_01269b18 = nullptr;

namespace {
template <class T> struct ReleaseReference {
    void operator()(T* object) const { if (object) object->removeReference(); }
};

bool HasName(const char* name) { return name && *name; }

const void* Vtable(const hkBaseObject& obj)
{
    const void* table = nullptr;
    std::memcpy(&table, &obj, sizeof(table));
    return table;
}

void FinishReferencedObject(void* storage, int finishing)
{
    // The PC finish constructor sets the vtable, leaving the loaded fields.
    ::new (storage) hkReferencedObject(FinishingFlag(finishing));
}

void CleanupReferencedObject(void* storage)
{
    static_cast<hkReferencedObject*>(storage)->~hkReferencedObject();
}

struct BaseDescriptors {
    // PC 0x012691C8 and 0x01268748. Field locations are measured on an
    // actual native object rather than copied from the old x86 offsets.
    char baseName[sizeof("hkBaseObject")] = "hkBaseObject";
    char refName[sizeof("hkReferencedObject")] = "hkReferencedObject";
    char memSize[sizeof("memSizeAndFlags")] = "memSizeAndFlags";
    char refCount[sizeof("referenceCount")] = "referenceCount";
    hkClassMember refMembers[2]{};
    hkClass base{};
    hkClass ref{};
    hkTypeInfo baseInfo{};
    hkTypeInfo refInfo{};
    const hkClass* classes[2] = {&base, &ref};
    const hkTypeInfo* types[2] = {&baseInfo, &refInfo};

    BaseDescriptors()
    {
        hkReferencedObject sample;
        const auto offset = [&](const void* p) {
            return static_cast<hkUint16>(static_cast<const char*>(p) - reinterpret_cast<const char*>(&sample));
        };
        refMembers[0] = {memSize, nullptr, nullptr, hkClassMember::TYPE_UINT16, hkClassMember::TYPE_VOID, 0,
                         hkClassMember::SERIALIZE_IGNORED, offset(&sample.m_memSizeAndFlags), nullptr};
        refMembers[1] = {refCount, nullptr, nullptr, hkClassMember::TYPE_INT16, hkClassMember::TYPE_VOID, 0,
                         hkClassMember::SERIALIZE_IGNORED, offset(&sample.m_referenceCount), nullptr};
        base.m_name = baseName;
        base.m_objectSize = static_cast<int>(sizeof(hkBaseObject));
        base.m_numImplementedInterfaces = 1;
        ref.m_name = refName;
        ref.m_parent = &base;
        ref.m_objectSize = static_cast<int>(sizeof(hkReferencedObject));
        ref.m_declaredMembers = {refMembers, 2};
        baseInfo = {baseName, nullptr, nullptr, nullptr, &typeid(hkBaseObject), base.m_objectSize};
        refInfo = {refName, FinishReferencedObject, CleanupReferencedObject, Vtable(sample),
                   &typeid(hkReferencedObject), ref.m_objectSize};
    }
};

BaseDescriptors& Descriptors() noexcept
{
    static BaseDescriptors descriptors;
    return descriptors;
}
}

hkClassNameRegistry::hkClassNameRegistry(const char* name) : name_(name ? name : "") {}
const char* hkClassNameRegistry::GetName() const { return name_.c_str(); }

const hkClass* hkClassNameRegistry::GetClassByName(const char* name) const
{
    if (!HasName(name))
        return nullptr;
    const auto found = classes_.find(name);
    return found == classes_.end() ? nullptr : found->second;
}

void hkClassNameRegistry::GetClasses(hkArrayBase<const hkClass*>& out) const
{
    FnvHavok::AppendClassPointers(out, classes_);
}

void hkClassNameRegistry::SetName(const char* name) { name_ = name ? name : ""; }

void hkClassNameRegistry::RegisterClass(const hkClass* cls, const char* alias)
{
    if (!cls || !HasName(alias ? alias : cls->m_name))
        throw std::invalid_argument("A Havok class registration needs a named descriptor");
    classes_.insert_or_assign(alias ? alias : cls->m_name, cls);
}

void hkClassNameRegistry::RegisterList(const hkClass* const* classes)
{
    if (classes)
        for (; *classes; ++classes)
            RegisterClass(*classes, nullptr);
}

// The retail merge at 0x00D47EB0 re-registers descriptor names; the one at
// 0x00D47AD0 copies the stored keys (which can be aliases).
void hkClassNameRegistry::Merge(const hkClassNameRegistry& source)
{
    if (&source != this)
        for (const auto& entry : source.classes_)
            RegisterClass(entry.second, nullptr);
}

void hkClassNameRegistry::MergeNamed(const hkClassNameRegistry& source)
{
    if (&source != this)
        for (const auto& entry : source.classes_)
            RegisterClass(entry.second, entry.first.c_str());
}

hkTypeInfoRegistry::hkTypeInfoRegistry() = default;

void hkTypeInfoRegistry::RegisterType(const hkTypeInfo* type)
{
    if (!type || !HasName(type->name) || type->objectSize <= 0)
        throw std::invalid_argument("A Havok type registration needs native type information");
    types_.insert_or_assign(type->name, type);
}

const hkTypeInfo* hkTypeInfoRegistry::GetTypeInfo(const char* name) const
{
    if (!HasName(name))
        return nullptr;
    const auto found = types_.find(name);
    return found == types_.end() ? nullptr : found->second;
}

const hkTypeInfo* hkTypeInfoRegistry::FinishLoadedObject(void* storage, const char* name) const
{
    if (!storage)
        return nullptr;
    const auto* info = GetTypeInfo(name);
    if (info && info->finish)
        info->finish(storage, finishing_);
    return info;
}

const hkTypeInfo* hkTypeInfoRegistry::CleanupLoadedObject(void* storage, const char* name) const
{
    if (!storage)
        return nullptr;
    const auto* info = GetTypeInfo(name);
    if (info && info->cleanup)
        info->cleanup(storage);
    return info;
}

void hkTypeInfoRegistry::Merge(const hkTypeInfoRegistry& source)
{
    if (&source != this)
        for (const auto& entry : source.types_)
            RegisterType(entry.second);
}

class hkNativeBuiltinTypeRegistry final : public hkReferencedObject {
public:
    hkNativeBuiltinTypeRegistry(hkTypeInfoRegistry& types, hkClassNameRegistry& names, hkVtableClassRegistry& tables)
        : types_(&types), names_(&names), tables_(&tables) {}

    virtual hkTypeInfoRegistry* GetTypeInfoRegistry() const { return types_; }
    virtual hkClassNameRegistry* GetClassNameRegistry() const { return names_; }
    virtual hkVtableClassRegistry* GetVtableClassRegistry() const { return tables_; }
    virtual void AddType(const hkTypeInfo* type, const hkClass* cls)
    {
        if (!type || !cls || !HasName(type->name) || !HasName(cls->m_name) ||
            type->objectSize != cls->m_objectSize || std::strcmp(type->name, cls->m_name))
            throw std::invalid_argument("Havok type information does not match its class");
        names_->RegisterClass(cls, nullptr);
        types_->RegisterType(type);
        if (type->vtable && cls->m_numImplementedInterfaces > 0)
            tables_->RegisterVtable(type->vtable, cls);
    }

    void Install(const FnvHavok::ReflectionCatalog& catalog)
    {
        if (!catalog.classes || !catalog.types || !catalog.classCount || !catalog.typeCount ||
            catalog.classCount > 65536 || catalog.typeCount > catalog.classCount)
            throw std::invalid_argument("Invalid Havok reflection catalog");

        // Stage every map first. Do not leave earlier singletons containing
        // partially registered objects if a later record fails validation.
        hkClassNameRegistry names(names_->GetName());
        hkTypeInfoRegistry types;
        hkVtableClassRegistry tables;
        std::unordered_set<const hkClass*> allClasses;
        for (std::size_t i = 0; i < catalog.classCount; ++i) {
            const auto* cls = catalog.classes[i];
            if (!cls || !HasName(cls->m_name) || cls->m_objectSize <= 0 ||
                cls->m_declaredMembers.m_iElementCount < 0 || cls->m_declaredEnums.m_iElementCount < 0 ||
                (cls->m_declaredMembers.m_iElementCount && !cls->m_declaredMembers.m_data) ||
                (cls->m_declaredEnums.m_iElementCount && !cls->m_declaredEnums.m_data) ||
                names.GetClassByName(cls->m_name))
                throw std::invalid_argument("Invalid or duplicate Havok class descriptor");
            names.RegisterClass(cls, nullptr);
            allClasses.insert(cls);
        }
        for (std::size_t i = 0; i < catalog.classCount; ++i) {
            const auto* cls = catalog.classes[i];
            std::size_t remaining = catalog.classCount;
            for (auto* p = cls->m_parent; p; p = p->m_parent) {
                if (!remaining-- || !allClasses.count(p))
                    throw std::invalid_argument("Invalid Havok class inheritance graph");
            }
        }
        for (std::size_t i = 0; i < catalog.typeCount; ++i) {
            const auto* type = catalog.types[i];
            const auto* cls = type ? names.GetClassByName(type->name) : nullptr;
            if (!cls || type->objectSize != cls->m_objectSize || types.GetTypeInfo(type->name))
                throw std::invalid_argument("Havok class and type-info catalogs disagree");
            types.RegisterType(type);
            if (type->vtable) // PC 0x00DB78A0 pairs vtables with class descriptors.
                tables.RegisterVtable(type->vtable, cls);
        }
        names_->classes_.swap(names.classes_);
        types_->types_.swap(types.types_);
        tables_->SwapEntries(tables);
    }

private:
    hkTypeInfoRegistry* types_;
    hkClassNameRegistry* names_;
    hkVtableClassRegistry* tables_;
};

hkNativeBuiltinTypeRegistry* DAT_01268b08 = nullptr;

const hkClass& hkBaseObject::staticClass() { return Descriptors().base; }
const hkClass& hkReferencedObject::staticClass() { return Descriptors().ref; }

FnvHavok::ReflectionCatalog FnvHavok::BaseObjectReflection() noexcept
{
    const auto& d = Descriptors();
    return {d.classes, std::size(d.classes), d.types, std::size(d.types)};
}

hkReferencedObject* FnvHavok::CreateTypeInfoRegistry() { return Own(new hkTypeInfoRegistry); }
void FnvHavok::PublishTypeInfoRegistry(hkReferencedObject* registry) noexcept
{
    auto* typed = static_cast<hkTypeInfoRegistry*>(registry);
    DAT_01269b18 = typed;
    hkSingleton<hkTypeInfoRegistry>::s_instance = typed;
}

hkReferencedObject* FnvHavok::CreateDefaultClassNameRegistry() { return Own(new hkClassNameRegistry); }
void FnvHavok::PublishDefaultClassNameRegistry(hkReferencedObject* registry) noexcept
{
    auto* typed = static_cast<hkClassNameRegistry*>(registry);
    DAT_01269b14 = typed;
    hkSingleton<hkClassNameRegistry>::s_instance = typed;
}

hkReferencedObject* FnvHavok::CreateBuiltinTypeRegistry(const ReflectionCatalog& catalog)
{
    auto* types = hkSingleton<hkTypeInfoRegistry>::s_instance;
    auto* names = hkSingleton<hkClassNameRegistry>::s_instance;
    auto* tables = hkSingleton<hkVtableClassRegistry>::s_instance;
    if (!types || !names || !tables)
        return nullptr; // retail 0x00D47820 defers until all three exist
    std::unique_ptr<hkNativeBuiltinTypeRegistry, ReleaseReference<hkNativeBuiltinTypeRegistry>>
        registry(Own(new hkNativeBuiltinTypeRegistry(*types, *names, *tables)));
    registry->Install(catalog);
    return registry.release();
}

void FnvHavok::PublishBuiltinTypeRegistry(hkReferencedObject* registry) noexcept
{
    DAT_01268b08 = static_cast<hkNativeBuiltinTypeRegistry*>(registry);
}
