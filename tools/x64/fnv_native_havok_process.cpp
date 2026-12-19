#include "hkProcessFactory.h"
#include "fnv_native_havok_ref.h"

#include <limits>
#include <stdexcept>

template<> hkSingleton<hkProcessFactory>::hkSingleton() = default;
template<> hkProcessFactory* hkSingleton<hkProcessFactory>::s_instance = nullptr;
hkProcessFactory* DAT_01269cd0 = nullptr;
hkProcessFactory* hkProcessFactory_registerProcess = nullptr;

// Four-byte tag slots in the retail PC image, written by the individual
// registerProcess/registerViewer calls. They are zero-filled before startup.
int DAT_01268fcc = 0; // Vehicle
int DAT_01268fe0 = 0; // Shape display
int DAT_01268ff0 = 0; // Phantom display
int hkpMousePickingViewer_m_tag = 0; // 0x01268ff8
int DAT_0126901c = 0; // Constraint
int hkInspectProcess_m_tag = 0; // 0x01269cd4
int hkStatisticsProcess_m_tag = 0; // 0x01269cd8

hkProcessFactory::hkProcessFactory() = default;

int hkProcessFactory::RegisterProcess(const char* name, Creator creator)
{
    if (!name || !*name || !creator)
        throw std::invalid_argument("Havok process registration needs a name and creator");
    std::lock_guard<std::recursive_mutex> lock(guard_);
    const int previous = GetProcessId(name);
    if (previous >= 0)
        return previous; // PC returns the existing tag, without replacing the callback.
    if (entries_.size() >= static_cast<std::size_t>((std::numeric_limits<int>::max)()))
        throw std::length_error("Too many Havok processes");
    const auto tag = static_cast<int>(entries_.size());
    entries_.push_back({name, creator});
    return tag;
}

const char* hkProcessFactory::GetProcessName(int tag) const
{
    std::lock_guard<std::recursive_mutex> lock(guard_);
    return tag >= 0 && static_cast<std::size_t>(tag) < entries_.size()
        ? entries_[static_cast<std::size_t>(tag)].name.c_str() : nullptr;
}

int hkProcessFactory::GetProcessId(const char* name) const
{
    if (!name)
        return -1;
    std::lock_guard<std::recursive_mutex> lock(guard_);
    for (std::size_t i = 0; i < entries_.size(); ++i)
        if (entries_[i].name == name)
            return static_cast<int>(i);
    return -1;
}

hkProcess* hkProcessFactory::CreateProcess(int tag, const Contexts& contexts) const
{
    std::lock_guard<std::recursive_mutex> lock(guard_);
    if (tag < 0 || static_cast<std::size_t>(tag) >= entries_.size())
        return nullptr;
    return entries_[static_cast<std::size_t>(tag)].creator(contexts);
}

hkProcess* hkProcessFactory::CreateProcess(const char* name, const Contexts& contexts) const
{
    std::lock_guard<std::recursive_mutex> lock(guard_);
    return CreateProcess(GetProcessId(name), contexts);
}

hkReferencedObject* FnvHavok::CreateProcessFactory() { return Own(new hkProcessFactory); }
void FnvHavok::PublishProcessFactory(hkReferencedObject* instance) noexcept
{
    auto* factory = static_cast<hkProcessFactory*>(instance);
    DAT_01269cd0 = factory;
    hkProcessFactory_registerProcess = factory;
    hkSingleton<hkProcessFactory>::s_instance = factory;
}

hkProcessFactory& FnvHavok::ProcessFactory()
{
    if (!DAT_01269cd0)
        throw std::logic_error("Havok process factory is not initialized");
    return *DAT_01269cd0;
}
