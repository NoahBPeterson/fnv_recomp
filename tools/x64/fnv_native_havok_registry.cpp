#include "fnv_native_havok_ref.h"
#include "hkMemoryRouter.h"
#include "hkVtableClassRegistry.h"

#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>

template<> hkSingleton<hkVtableClassRegistry>::hkSingleton() = default;
template<> hkVtableClassRegistry* hkSingleton<hkVtableClassRegistry>::s_instance = nullptr;
hkVtableClassRegistry* DAT_01269b10 = nullptr;

void hkVtableClassRegistry::RegisterVtable(const void* table, const hkClass* cls)
{
    if (!table || !cls)
        throw std::invalid_argument("A Havok vtable registration needs a vtable and a class");
    classes_.insert_or_assign(table, cls);
}

const hkClass* hkVtableClassRegistry::GetClassFromVirtualInstance(const void* object) const
{
    if (!object)
        return nullptr;
    const void* table = nullptr;
    std::memcpy(&table, object, sizeof(table));
    const auto it = classes_.find(table);
    return it == classes_.end() ? nullptr : it->second;
}

void FnvHavok::ReserveClassPointers(hkArrayBase<const hkClass*>& out, std::size_t additional)
{
    const int maxCount = (std::numeric_limits<int>::max)() / static_cast<int>(sizeof(const hkClass*));
    if (out.m_iElementCount < 0 || out.m_iElementCount > out.getCapacity() ||
        out.getCapacity() > maxCount || (out.getCapacity() && !out.m_data) ||
        additional > static_cast<std::size_t>(maxCount - out.m_iElementCount))
        throw std::length_error("Havok class array has invalid bounds");
    const int count = out.m_iElementCount + static_cast<int>(additional);
    if (count > out.getCapacity()) {
        auto& heap = hkMemoryRouter::getInstance().heap();
        const int bytes = count * static_cast<int>(sizeof(const hkClass*));
        auto** next = static_cast<const hkClass**>(heap.blockAlloc(bytes));
        if (!next)
            throw std::bad_alloc{};
        if (out.m_data) {
            std::memcpy(next, out.m_data, sizeof(*next) * static_cast<std::size_t>(out.m_iElementCount));
            if (out.m_iCapacityState >= 0)
                heap.blockFree(out.m_data, out.getCapacity() * static_cast<int>(sizeof(*next)));
        }
        out.m_data = next;
        out.m_iCapacityState = count;
    }
}

void hkVtableClassRegistry::GetClasses(hkArrayBase<const hkClass*>& out) const { FnvHavok::AppendClassPointers(out, classes_); }

hkReferencedObject* FnvHavok::CreateVtableClassRegistry() { return Own(new hkVtableClassRegistry); }
void FnvHavok::PublishVtableClassRegistry(hkReferencedObject* registry) noexcept
{
    auto* typed = static_cast<hkVtableClassRegistry*>(registry);
    DAT_01269b10 = typed;
    hkSingleton<hkVtableClassRegistry>::s_instance = typed;
}
