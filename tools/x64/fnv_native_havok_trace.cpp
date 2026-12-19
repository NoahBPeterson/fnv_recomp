#include "fnv_native_havok_trace.h"
#include "fnv_native_havok_ref.h"
#include "hkStreamWriter.h"

#include <array>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <utility>

template<> hkSingleton<hkTraceStream>::hkSingleton() = default;
template<> hkTraceStream* hkSingleton<hkTraceStream>::s_instance = nullptr;
hkTraceStream* DAT_012691f8 = nullptr;

hkTraceStream::hkTraceStream() = default;
hkTraceStream::~hkTraceStream() { if (writer_) writer_->removeReference(); }

void hkTraceStream::SetWriter(hkStreamWriter* writer)
{
    hkStreamWriter* previous;
    {
        std::lock_guard<std::mutex> lock(guard_);
        if (writer == writer_)
            return;
        if (writer)
            writer->addReference();
        previous = std::exchange(writer_, writer);
    }
    if (previous)
        previous->removeReference();
}

void hkTraceStream::SetSuppressed(const char* title, bool suppressed)
{
    if (!title || !*title)
        return;
    std::lock_guard<std::mutex> lock(guard_);
    if (suppressed)
        suppressed_.insert(title);
    else
        suppressed_.erase(title);
}

std::uint32_t hkTraceStream::EntryCount() const
{
    std::lock_guard<std::mutex> lock(guard_);
    return entries_;
}

void hkTraceStream::Print(const char* title, const char* format, ...)
{
    if (!title || !format)
        return;
    std::lock_guard<std::mutex> lock(guard_);
    if (suppressed_.count(title))
        return;
    ++entries_;
    if (!writer_)
        return;
    std::array<char, 0x400> text{};
    if (*format == '#') {
        std::snprintf(text.data(), text.size(), "%4u\t\t", entries_);
        writer_->write(text.data(), static_cast<int>(std::strlen(text.data())));
        ++format;
    }
    va_list args;
    va_start(args, format);
    const int length = std::vsnprintf(text.data(), text.size(), format, args);
    va_end(args);
    if (length > 0)
        writer_->write(text.data(), static_cast<int>(std::strlen(text.data())));
}

hkReferencedObject* FnvHavok::CreateTraceStream() { return Own(new hkTraceStream); }
void FnvHavok::PublishTraceStream(hkReferencedObject* instance) noexcept
{
    auto* trace = static_cast<hkTraceStream*>(instance);
    DAT_012691f8 = trace;
    hkSingleton<hkTraceStream>::s_instance = trace;
}
