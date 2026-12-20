// Exercise the compiled Gamebryo matrix provider, not a renderer substitute.
#include "NiMatrix3.h"

float __cdecl AcosClamped(float);
float __cdecl NiFastATan2(float, float);

namespace {
void checkMatrixMath()
{
    const float left[3][3] = {{1, 2, 3}, {-4, 5, 6}, {7, 8, 9}};
    const float right[3][3] = {{0, -1, 0}, {1, 0, 0}, {0, 0, 2}};
    const float expected[3][3] = {{2, -1, 6}, {5, 4, 12}, {8, -7, 18}};
    NiMatrix3 a, b;
    std::memcpy(a.m_pEntry, left, sizeof(left));
    std::memcpy(b.m_pEntry, right, sizeof(right));
    for (unsigned column = 0; column < 3; ++column) {
        NiPoint3 out;
        a.GetCol(column, out);
        assert(out.x == left[0][column] && out.y == left[1][column] && out.z == left[2][column]);
    }
    assert(std::memcmp(a.m_pEntry, left, sizeof(left)) == 0);
    const auto product = a * b;
    assert(std::memcmp(product.m_pEntry, expected, sizeof(expected)) == 0);
    checkViewerText(product.GetViewerString("matrix"), "matrix = ((2,-1,6),(5,4,12),(8,-7,18))");

    constexpr float pi = 3.1415927410125732f;
    assert(AcosClamped(-2) == pi && AcosClamped(2) == 0.f);
    assert(AcosClamped(0) == pi * 0.5f);
    assert(NiFastATan2(0, 0) == 0);
    for (float x : {-3.f, 0.f, 3.f})
        for (float y : {-5.f, -1.f, 0.f, 1.f, 5.f})
            if (x || y)
                assert(std::fabs(NiFastATan2(y, x) - std::atan2(y, x)) < 0.00002f);
    const float halfPi = 0.5f * pi;
    auto check = [](const NiMatrix3& m, const float (&values)[3][3]) {
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                assert(std::fabs(m.m_pEntry[i][j] - values[i][j]) < 0.000001f);
    };
    a.MakeYRotation(halfPi);
    check(a, {{0, 0, -1}, {0, 1, 0}, {1, 0, 0}});
    a.FromEulerAnglesXYZ(halfPi, halfPi, 0);
    check(a, {{0, 0, -1}, {1, 0, 0}, {0, -1, 0}});
    a.FromEulerAnglesZYX(0, halfPi, halfPi);
    check(a, {{0, 1, 0}, {0, 0, 1}, {1, 0, 0}});
    a.FromEulerAnglesZXY(halfPi, halfPi, 0);
    check(a, {{0, 0, 1}, {-1, 0, 0}, {0, -1, 0}});
    a.FromEulerAnglesXYZ(0.4f, -0.31f, 0.9f);
    float x, y, z;
    assert(a.ToEulerAnglesXYZ(x, y, z));
    assert(std::fabs(x - 0.4f) < 0.00002f && std::fabs(y + 0.31f) < 0.00002f &&
           std::fabs(z - 0.9f) < 0.00002f);
}

void checkMatrixStreams()
{
    const float initial[3][3] = {{1.e-8f, -1.e-8f, -0.f}, {2.e-8f, -2.e-8f, 0.f}, {1, -2, 3}};
    const float expected[3][3] = {{0.f, 0.f, -0.f}, {2.e-8f, -2.e-8f, 0.f}, {1, -2, 3}};
    OrderedStreamIO input, output;
    std::memcpy(input.bytes, initial, sizeof(initial));
    NiStream stream;
    NiMatrix3 matrix;
    stream.m_pkIstr = &input;
    matrix.LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(input.GetPosition() == 36 && std::memcmp(initial, matrix.m_pEntry, 36) == 0);
    stream.m_pkOstr = &output;
    matrix.SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == 36 && std::memcmp(output.bytes, expected, 36) == 0);
    assert(std::memcmp(matrix.m_pEntry, expected, 36) == 0);
    for (bool write : {false, true}) {
        OrderedStreamIO partial;
        partial.limit = 35;
        if (write)
            stream.m_pkOstr = &partial;
        else
            stream.m_pkIstr = &partial;
        try {
            if (write)
                matrix.SaveBinary(stream);
            else
                matrix.LoadBinary(stream);
            std::abort();
        } catch (const std::runtime_error&) {
            assert(partial.GetPosition() == partial.limit);
        }
        stream.m_pkOstr = stream.m_pkIstr = nullptr;
    }
}
}
