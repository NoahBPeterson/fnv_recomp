#pragma once
#include "fnv_native_allocator.h"
#include <climits>
#include <cstdio>
#include <cstring>

namespace {
// The PC routines all allocate through 0x00aa1070 and format through
// 0x00a305b0. The per-type extra space includes the trailing null.
template<class... Args>
char* FormatViewerLine(const char* name, size_t extra, const char* format, Args... args)
{
    if (!name)
        return nullptr;
    const size_t length = std::strlen(name);
    if (extra > UINT_MAX || length > UINT_MAX - extra)
        return nullptr;
    const auto capacity = static_cast<unsigned>(length + extra);
    auto* text = static_cast<char*>(_NiMalloc_00aa1070(capacity));
    if (!text)
        return nullptr;
    const int written = std::snprintf(text, capacity, format, args...);
    if (written < 0 || static_cast<unsigned>(written) >= capacity) {
        _NiFree_00aa10f0(text);
        return nullptr;
    }
    text[capacity - 1] = '\0';
    return text;
}

template<class... Args>
char* FormatViewerText(const char* name, size_t extra, const char* format, Args... args)
{
    return FormatViewerLine(name, extra, format, name, args...);
}
}
