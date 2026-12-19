#pragma once

#include <limits>
#include <new>
#include <type_traits>

namespace fnv_x64
{
struct TrivialArrayCleanup
{
    void operator()(void*) const {}
};
constexpr TrivialArrayCleanup trivial_array_cleanup{};

template <typename T>
constexpr size_t array_prefix = std::is_trivially_destructible<T>::value ? 0
    : (alignof(T) > sizeof(size_t) ? alignof(T) : sizeof(size_t));

template <typename T, typename Allocate, typename Release>
T* allocate_array(size_t count, Allocate allocate, Release release)
{
    static_assert(!std::is_same<Release, TrivialArrayCleanup>::value
                  || std::is_trivially_default_constructible<T>::value,
                  "A throwing array constructor needs the matching engine deallocator");
    constexpr size_t prefix = array_prefix<T>;
    if (count > ((std::numeric_limits<size_t>::max)() - prefix) / sizeof(T))
        throw std::bad_array_new_length();
    const size_t bytes = prefix + count * sizeof(T);
    auto* storage = static_cast<unsigned char*>(allocate(bytes ? bytes : 1));
    if (!storage)
        throw std::bad_alloc();

    T* elements = reinterpret_cast<T*>(storage + prefix);
    size_t initialized = 0;
    try
    {
        for (; initialized != count; ++initialized)
            ::new (static_cast<void*>(elements + initialized)) T;
    }
    catch (...)
    {
        while (initialized)
            elements[--initialized].~T();
        release(storage);
        throw;
    }
    if (prefix)
        ::new (static_cast<void*>(storage + prefix - sizeof(size_t))) size_t(count);
    return elements;
}

template <typename T, typename Release>
void release_array(T* elements, Release release)
{
    if (!elements)
        return;
    constexpr size_t prefix = array_prefix<T>;
    auto* storage = reinterpret_cast<unsigned char*>(elements) - prefix;
    if (prefix)
    {
        size_t count = *reinterpret_cast<size_t*>(storage + prefix - sizeof(size_t));
        while (count)
            elements[--count].~T();
    }
    release(storage);
}
}
