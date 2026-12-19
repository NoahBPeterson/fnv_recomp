// Standalone checks for the native compatibility helpers, without game assets.
#include "fnv_asm_helpers.h"
#include "fnv_x64_arrays.h"
#include "fnv_x64_mmx.h"

#include <cmath>
#include <cstdlib>

namespace
{
struct Point
{
    float x, y, z;
};

struct Element
{
    static int alive;
    static int attempts;
    static int throw_at;

    Element()
    {
        if (++attempts == throw_at)
            throw attempts;
        ++alive;
    }
    ~Element() { --alive; }
};
int Element::alive = 0;
int Element::attempts = 0;
int Element::throw_at = 0;

bool check_array()
{
    int allocations = 0;
    int releases = 0;
    auto allocate = [&](size_t size) {
        void* storage = std::malloc(size);
        if (storage)
            ++allocations;
        return storage;
    };
    auto release = [&](void* storage) {
        ++releases;
        std::free(storage);
    };
    auto* elements = fnv_x64::allocate_array<Element>(5, allocate, release);
    if (Element::alive != 5)
        return false;
    fnv_x64::release_array(elements, release);
    if (Element::alive != 0 || allocations != 1 || releases != 1)
        return false;

    Element::attempts = 0;
    Element::throw_at = 3;
    try
    {
        fnv_x64::allocate_array<Element>(5, allocate, release);
        return false;
    }
    catch (int attempt)
    {
        return attempt == 3 && Element::alive == 0 && allocations == 2 && releases == 2;
    }
}

bool check_math()
{
    const Point source[] = {{1, 2, 3}, {-1, 0, 2}};
    const float matrix[] = {0, 1, 0, 0, 0, -1, 2, 0, 0};
    Point target[2];
    fnv_TransformPoints(2, source, target, matrix, 1.0f, 4.0f, -2.0f);
    if (target[0].x != 3 || target[0].y != 1 || target[0].z != 0
        || target[1].x != 1 || target[1].y != 2 || target[1].z != -4)
        return false;
    float sine = 0.0f, cosine = 0.0f;
    fnv_SinCos(1.5707963267948966f, sine, cosine);
    return std::abs(sine - 1.0f) < 0.000001f && std::abs(cosine) < 0.000001f
        && fnv_FloatToInt(2.5f) == 2 && fnv_FloatToInt(-3.5f) == -4;
}

bool check_mmx()
{
    using namespace fnv_x64;
    const auto a = mmx_set32(0x12347fff, 0x00010002);
    const auto b = mmx_set32(0x11110001, 0x00010003);
    return static_cast<unsigned long long>(mmx_add16(a, b).m64_i64) == 0x2345800000020005ull
        && static_cast<unsigned long long>(mmx_eq16(a, b).m64_i64) == 0x00000000ffff0000ull
        && static_cast<unsigned long long>(mmx_gt16(a, b).m64_i64) == 0xffffffff00000000ull
        && static_cast<unsigned long long>(mmx_unpack32(a, b).m64_i64) == 0x0001000300010002ull
        && static_cast<unsigned long long>(mmx_shift_right64(a, 32).m64_i64) == 0x12347fffull;
}
}

int main()
{
    if (!check_math())
        return 1;
    if (!check_mmx())
        return 2;
    if (!check_array())
        return 3;
    return 0;
}
