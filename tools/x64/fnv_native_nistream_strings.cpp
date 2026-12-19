#include "NiFixedString.h"
#include "NiStream.h"
#include "fnv_native_nistream.h"
#include "fnv_native_allocator.h"
#include "fnv_native_stream_bytes.h"

#include <cstring>
#include <new>
#include <utility>

namespace FnvNif {

void AssignFixedString(NiFixedString& target, const NiFixedString& source)
{
    auto replacement = source.m_kHandle;
    if (replacement != target.m_kHandle) {
        NiGlobalStringTable::IncRefCount(replacement);
        NiGlobalStringTable::DecRefCount(target.m_kHandle);
        target.m_kHandle = replacement;
    }
}

}

namespace {
using FixedStrings = NiStream::NiTLargeArrayStorage<NiFixedString>;

struct StringSlots {
    NiFixedString* data;
    unsigned constructed = 0;

    explicit StringSlots(unsigned count)
        : data(count ? static_cast<NiFixedString*>(FnvMemory::Allocate(sizeof(NiFixedString) * count)) : nullptr)
    {
        if (count && !data)
            throw std::bad_alloc();
        for (; constructed < count; ++constructed)
            ::new (data + constructed) NiFixedString();
    }
    ~StringSlots()
    {
        while (constructed)
            data[--constructed].~NiFixedString();
        FnvMemory::Free(data);
    }
    StringSlots(const StringSlots&) = delete;
    StringSlots& operator=(const StringSlots&) = delete;

    void SwapWith(FixedStrings& storage)
    {
        auto* previous = storage.m_pBase;
        storage.m_pBase = data;
        data = previous;
        std::swap(storage.m_uiMaxSize, constructed);
    }
};
}

void NiStream::ClearFixedStrings()
{
    StringSlots empty(0);
    empty.SwapWith(m_kFixedStrings);
    m_kFixedStrings.m_uiSize = m_kFixedStrings.m_uiESize = 0;
}

bool NiStream::LoadFixedStrings()
{
    if (!m_pkIstr)
        return false;
    std::vector<std::string> strings;
    FnvNif::Error error;
    if (!FnvNif::ReadStringTable(*m_pkIstr, strings, error)) {
        m_uiLastError = error.code;
        strcpy_s(m_acLastErrorMessage, sizeof(m_acLastErrorMessage), error.message.c_str());
        return false;
    }
    const auto count = static_cast<unsigned>(strings.size());
    StringSlots entries(count);
    for (unsigned i = 0; i < count; ++i)
        entries.data[i].m_kHandle = NiGlobalStringTable::AddString(strings[i].c_str());
    entries.SwapWith(m_kFixedStrings);
    m_kFixedStrings.m_uiSize = m_kFixedStrings.m_uiESize = count;
    return true;
}

bool NiStream::RegisterFixedString(const NiFixedString& value)
{
    if (value.m_kHandle == NiGlobalStringTable::ms_pcEmptyString)
        return true;
    auto& strings = m_kFixedStrings;
    for (unsigned i = 0; i < strings.m_uiSize; ++i)
        if (strings.m_pBase[i].m_kHandle == value.m_kHandle)
            return true;
    if (strings.m_uiSize == strings.m_uiMaxSize) {
        const auto growth = strings.m_uiMaxSize ? strings.m_uiMaxSize : 128U;
        if (growth > 0x100000U - strings.m_uiMaxSize)
            return false;
        StringSlots replacement(strings.m_uiMaxSize + growth);
        for (unsigned i = 0; i < strings.m_uiSize; ++i)
            FnvNif::AssignFixedString(replacement.data[i], strings.m_pBase[i]);
        replacement.SwapWith(strings);
    }
    FnvNif::AssignFixedString(strings.m_pBase[strings.m_uiSize++], value);
    ++strings.m_uiESize;
    return true;
}

void NiStream::ReadFixedString(NiFixedString& value)
{
    // PC 0x00A64EA0: pre-20.1 strings are prefixed with a 32-bit byte count.
    unsigned length = 0;
    FnvStartup::ReadStreamValue(*this, length);
    if (length > 0x100000U)
        throw std::runtime_error("Inline NIF string is too long");
    std::string text(length, '\0');
    FnvStartup::ReadStreamBytes(*this, text.data(), length, 1);
    if (std::memchr(text.data(), 0, length))
        throw std::runtime_error("Invalid inline NIF string");
    NiFixedString parsed(length ? text.c_str() : nullptr);
    FnvNif::AssignFixedString(value, parsed);
}

void NiStream::ReadStringTableEntry(NiFixedString& value)
{
    // PC 0x00A64DF0: this reader takes an index, not a string length.
    unsigned index = 0;
    FnvStartup::ReadStreamValue(*this, index);
    if (index == 0xffffffffU) {
        NiFixedString empty;
        FnvNif::AssignFixedString(value, empty);
        return;
    }
    if (!m_kFixedStrings.m_pBase || index >= m_kFixedStrings.m_uiSize)
        throw std::runtime_error("NIF string index is out of range");
    FnvNif::AssignFixedString(value, m_kFixedStrings.m_pBase[index]);
}

void NiStream::WriteFixedString(const NiFixedString& value)
{
    unsigned index = 0xffffffffU;
    if (value.m_kHandle != NiGlobalStringTable::ms_pcEmptyString)
        for (unsigned i = 0; i < m_kFixedStrings.m_uiESize; ++i) {
            if (m_kFixedStrings.m_pBase[i].m_kHandle == value.m_kHandle) {
                index = i;
                break;
            }
        }
    FnvStartup::WriteStreamValue(*this, index);
}

void NiStream::SerializeString(const char* handleAddress)
{
    // The address-named PC API passed the address of a NiFixedString handle
    // under an inaccurate const char* declaration. Never interpret it as text.
    char* handle = nullptr;
    if (handleAddress)
        std::memcpy(&handle, handleAddress, sizeof(handle));
    NiFixedString value;
    NiGlobalStringTable::IncRefCount(handle);
    value.m_kHandle = handle;
    WriteFixedString(value);
}
