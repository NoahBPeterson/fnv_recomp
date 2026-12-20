// Link the compiled game provider; none of its arithmetic is duplicated here.
#if !defined(_M_IX86) || defined(NDEBUG)
#error This test requires Win32 and enabled assertions.
#endif
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include "NiPoint3.h"
#include "NiPoint3Unitize.h"
#include "NiMathTolerance.h"

static unsigned bits(float value)
{
    unsigned result;
    std::memcpy(&result, &value, sizeof(result));
    return result;
}

int main()
{
    constexpr float epsilon = FnvMath::zeroTolerance;
    assert(bits(epsilon) == 0x358637bd);
    unsigned long long wide;
    std::memcpy(&wide, &FnvMath::wideZeroTolerance, sizeof(wide));
    assert(wide == 0x3eb0c6f7a0000000ull);

    struct Pair { NiPoint3 point; unsigned sentinel; } pair;
    pair.sentinel = 0x1234abcd;
    auto check = [&](float x, float y, float z, unsigned a, unsigned b, unsigned c) {
        auto& v = pair.point;
        v.x = x;
        v.y = y;
        v.z = z;
        v.Unitize_004a0c10();
        assert(bits(v.x) == a && bits(v.y) == b && bits(v.z) == c);
        assert(pair.sentinel == 0x1234abcd);
        // Some legacy callers expose only float components, not a NiPoint3.
        struct Record { float a; unsigned id; float b; unsigned flags; float c; };
        Record item{x, 37, y, 0xbad00bad, z};
        FnvMath::UnitizeComponents(item.a, item.b, item.c);
        assert(bits(item.a) == a && bits(item.b) == b && bits(item.c) == c);
        assert(item.id == 37 && item.flags == 0xbad00bad);
    };

    check(-0.0f, 0, 0, 0, 0, 0);
    check(std::nextafter(epsilon, 0.0f), 0, 0, 0, 0, 0);
    check(0, -epsilon, 0, 0, 0, 0);
    check(0, 0, std::nextafter(epsilon, 1.0f), 0, 0, 0x3f800000);
    check(1, std::numeric_limits<float>::quiet_NaN(), -1, 0, 0, 0);
    check(3, 4, 0, 0x3f19999a, 0x3f4ccccd, 0);
    check(1, -2, 3.5f, 0x3e768cdc, 0xbef68cdc, 0x3f57bb40);
    // Distinguishes PC rounding after the sum of squares from rounding each product.
    check(3.0f / 11, 3.0f / 17, -3.0f / 43, 0x3f522353, 0x3f07f8bd, 0xbe570661);
    std::puts("Win32 NiPoint3: cutoff bytes, boundary, unordered, sign, rounding and adjacent storage passed");
}
