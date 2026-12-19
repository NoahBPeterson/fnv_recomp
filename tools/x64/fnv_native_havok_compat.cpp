#include "fnv_native_havok_compat.h"
#include "fnv_native_havok_ref.h"
#include "fnv_native_allocator.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>
#include <stdexcept>
#include <vector>

namespace {
constexpr std::uintptr_t Owned = 1;

const char* Pointer(const char* tagged)
{
    return reinterpret_cast<const char*>(reinterpret_cast<std::uintptr_t>(tagged) & ~Owned);
}

const char* NewString(const char* text) noexcept
{
    if (!text)
        return nullptr;
    const auto size = std::strlen(text) + 1;
    auto* memory = static_cast<char*>(FnvMemory::Allocate(size, 16));
    if (!memory)
        return nullptr;
    std::memcpy(memory, text, size);
    return reinterpret_cast<const char*>(reinterpret_cast<std::uintptr_t>(memory) | Owned);
}

void Format(hkStringPtr& out, const char* format, va_list args)
{
    if (!format) {
        out.release();
        return;
    }
    va_list measured;
    va_copy(measured, args);
    const int count = std::vsnprintf(nullptr, 0, format, measured);
    va_end(measured);
    if (count < 0)
        return;
    std::vector<char> buffer(static_cast<std::size_t>(count) + 1);
    if (std::vsnprintf(buffer.data(), buffer.size(), format, args) == count)
        out.Assign(buffer.data());
}
}

hkStringPtr::hkStringPtr() throw() : m_stringAndFlag(nullptr) {}
hkStringPtr::hkStringPtr(FinishingFlag) throw() {} // PC 0x00CB0A70 leaves loaded bytes alone.
hkStringPtr::~hkStringPtr() throw() { release(); }

const char* hkStringPtr::cString() const { return Pointer(m_stringAndFlag); }
void hkStringPtr::Init() { m_stringAndFlag = nullptr; }
void hkStringPtr::release()
{
    if (reinterpret_cast<std::uintptr_t>(m_stringAndFlag) & Owned)
        FnvMemory::Free(const_cast<char*>(cString()));
    Init();
}
void hkStringPtr::Assign(const char* text)
{
    if (text == cString())
        return;
    const auto* next = NewString(text);
    if (text && !next)
        return; // no-throw matching API; preserve the prior value on failure
    release();
    m_stringAndFlag = next;
}
void hkStringPtr::operator=(const char* text) throw() { Assign(text); }
void hkStringPtr::CopyFrom(const hkStringPtr* text) { Assign(text ? text->cString() : nullptr); }
void hkStringPtr::FUN_00cb0a60() { Init(); }
void hkStringPtr::Object_UpdateFields_00cb0c00() { release(); }
void hkStringPtr::UpdateState_00cb0c30(const hkStringPtr* text) { CopyFrom(text); }

void hkStringPtr::printf(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    try { Format(*this, fmt, args); }
    catch (...) { va_end(args); throw; }
    va_end(args);
}
void hkStringPtr::printf_00cb0c70(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    try { Format(*this, fmt, args); }
    catch (...) { va_end(args); throw; }
    va_end(args);
}

template<> hkSingleton<hkSerializeDeprecated>::hkSingleton() = default;
template<> hkSerializeDeprecated* hkSingleton<hkSerializeDeprecated>::s_instance = nullptr;
hkSerializeDeprecated* DAT_01269b74 = nullptr;

hkSerializeDeprecated::hkSerializeDeprecated() = default;

// Retail startup uses the uninitialized compatibility implementation
// at 0x010D6260. Its status functions fail; it does not load legacy data.
hkResult hkSerializeDeprecated::SaveOldPackfile(const void*, const hkClass*, hkStreamWriter*, const void*, void*) const
{
    return HK_FAILURE; // PC 0x00DBA5B0.
}
bool hkSerializeDeprecated::IsOldPackfileSupported(const char*) const { return false; } // PC 0x00DBA5C0.
void* hkSerializeDeprecated::LoadOldPackfile(hkStreamReader*, const void*, FnvHavok::PackfileLoadError* error) const
{
    if (error) {
        error->status = 7;
        error->message.Assign("Call hkSerializeDeprecated::initDeprecated() to include loading support for this file");
    }
    return nullptr;
}
void* hkSerializeDeprecated::LoadOldPackfileOnHeap(hkStreamReader* input, const void* format,
                                                 FnvHavok::PackfileLoadError* error) const
{
    return LoadOldPackfile(input, format, error);
}

hkReferencedObject* FnvHavok::CreateSerializeDeprecated() { return Own(new hkSerializeDeprecated); }
void FnvHavok::PublishSerializeDeprecated(hkReferencedObject* node) noexcept
{
    auto* self = static_cast<hkSerializeDeprecated*>(node);
    DAT_01269b74 = self;
    hkSingleton<hkSerializeDeprecated>::s_instance = self;
}

hkSerializeDeprecated& FnvHavok::DeprecatedSerialization()
{
    if (!DAT_01269b74)
        throw std::logic_error("Havok compatibility serializer is not initialized");
    return *DAT_01269b74;
}
