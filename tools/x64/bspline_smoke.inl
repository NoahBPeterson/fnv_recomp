// Independent Cox-de Boor recurrence for the open uniform cubic knot vector.
// Production uses distinct closed forms for 4, 5, 6 and 7+ control points.
static double SplineWeight(int i, int count, int degree, double x)
{
    const auto knot = [count](int j) {
        return j <= 3 ? 0 : (j >= count ? count - 3 : j - 3);
    };
    if (degree == 0)
        return (x >= knot(i) && x < knot(i + 1)) || (x == count - 3 && i == count - 1);
    const int left = knot(i + degree) - knot(i);
    const int right = knot(i + degree + 1) - knot(i + 1);
    double weight = 0;
    if (left)
        weight += (x - knot(i)) / left * SplineWeight(i, count, degree - 1, x);
    if (right)
        weight += (knot(i + degree + 1) - x) / right * SplineWeight(i + 1, count, degree - 1, x);
    return weight;
}

static void CheckSplineBasis()
{
    using Basis = BSplineBasis<float, 3>;
    static_assert(sizeof(Basis) == 32 && offsetof(Basis, m_fLastTime) == 20);
    static_assert(sizeof(NiBSplineBasisData) == 40 && offsetof(NiBSplineBasisData, m_kBasisDegree3) == 8);
    static_assert(sizeof(NiBSplineData) == 24 && offsetof(NiBSplineData, m_pasCompactControlPoints) == 12);
    NiBSplineBasisData owner{};
    Basis& basis = owner.GetBSplineBasis();
    assert(&basis == &owner.m_kBasisDegree3);
    for (int count : {4, 5, 6, 7, 8, 12}) {
        basis.m_iNumControlPoints = count;
        basis.m_fLastTime = -1.f;
        for (int step = 0; step <= 32; ++step) {
            float time = step / 32.f;
            int first = -1, last = -1;
            basis.ComputeBasisWeights(time, first, last);
            const double x = double(time) * (count - 3);
            assert(first == (time == 1.f ? count - 4 : int(x)) && last == first + 3);
            for (int j = 0; j < 4; ++j)
                assert(std::fabs(basis.m_afWeights[j] - SplineWeight(first + j, count, 3, x)) < 2.e-6);
        }
    }
    int first, last;
    basis.ComputeBasisWeights(0.f, first, last);
    basis.m_afWeights[0] = 42.f;
    first = last = -10;
    basis.ComputeBasisWeights(0.f, first, last);
    assert(first == 0 && last == 3 && basis.m_afWeights[0] == 42.f);
    basis.ComputeBasisWeights(-0.f, first, last);
    assert(basis.m_afWeights[0] == 1.f && std::signbit(basis.m_fLastTime));
}

static void CheckSplineValues()
{
    NiBSplineBasisData owner{};
    owner.m_kBasisDegree3.m_iNumControlPoints = 6;
    owner.m_kBasisDegree3.m_fLastTime = -1.f;
    // Padding before the first sample checks that the handle is an element
    // offset, independent of the vector dimensions and the chosen span.
    constexpr unsigned handle = 3;
    short packed[handle + 6 * 4]{};
    float plain[handle + 6 * 4]{};
    for (unsigned j = 0; j < handle + 6 * 4; ++j) {
        packed[j] = static_cast<short>(int((j * 12923u) % 65535) - 32767);
        plain[j] = float(packed[j] / 32767.0 * 3.75 - .5);
    }
    NiBSplineData data{};
    data.m_pafControlPoints = plain;
    data.m_pasCompactControlPoints = packed;
    data.m_uiControlPointCount = data.m_uiCompactControlPointCount = handle + 6 * 4;
    for (unsigned dim : {1, 3, 4}) {
        for (float t : {0.f, .25f, .5f, .75f, 1.f}) {
            float fromFloat[5]{}, fromShort[5]{};
            fromFloat[dim] = fromShort[dim] = 123.f;
            data.CalculateSplineValue(t, fromFloat, dim, &owner, handle);
            data.CalculateSplineValue(t, fromShort, dim, &owner, handle, -.5f, 3.75f);
            assert(fromFloat[dim] == 123.f && fromShort[dim] == 123.f);
            for (unsigned c = 0; c < dim; ++c) {
                double expected = 0.;
                for (unsigned i = 0; i < 6; ++i)
                    expected += SplineWeight(i, 6, 3, 3. * t) * plain[handle + dim * i + c];
                assert(std::fabs(fromFloat[c] - expected) < 2.e-6);
                assert(std::fabs(fromShort[c] - expected) < 2.e-6);
            }
        }
    }
    data.m_pafControlPoints = nullptr;
    data.m_pasCompactControlPoints = nullptr;
}
