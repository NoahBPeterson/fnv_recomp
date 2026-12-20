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

// Record the exact scalar and array transfers, including the legacy group ID.
struct SplineTransfer final : NiBinaryStream
{
    unsigned char bytes[128]{};
    unsigned used = 0;
    unsigned calls = 0;
    unsigned widths[6]{}, lengths[6]{};

    SplineTransfer()
    {
        m_pfnRead = [](NiBinaryStream* stream, void* dest, unsigned size, unsigned* width, unsigned count) {
            auto& input = *static_cast<SplineTransfer*>(stream);
            assert(input.GetPosition() + size <= input.used);
            std::memcpy(dest, input.bytes + input.GetPosition(), size);
            return input.Record(size, width, count);
        };
        m_pfnWrite = [](NiBinaryStream* stream, const void* source, unsigned size, unsigned* width, unsigned count) {
            auto& output = *static_cast<SplineTransfer*>(stream);
            assert(output.used == output.GetPosition());
            output.Append(source, size);
            return output.Record(size, width, count);
        };
    }

    void Append(const void* p, unsigned size)
    {
        assert(used + size <= sizeof(bytes));
        std::memcpy(bytes + used, p, size);
        used += size;
    }
    unsigned Record(unsigned size, unsigned* width, unsigned n)
    {
        assert(n == 1 && calls < 6);
        lengths[calls] = size;
        widths[calls++] = *width;
        return size;
    }
};

static void CheckSplineObjects()
{
    TestContext cloning;
    NiPointer<NiObject> owner(NiBSplineBasisData::CreateObject());
    auto* basis = static_cast<NiBSplineBasisData*>(owner.m_pObject);
    auto& cache = basis->GetBSplineBasis();
    assert(owner->GetRTTI() == &NiBSplineBasisData::ms_RTTI);
    assert(cache.m_iNumControlPoints == 0 && cache.m_fLastTime == -1.f);
    assert(cache.m_iMinControlPoint == 0 && cache.m_iMaxControlPoint == 3);
    {
        SplineTransfer input, output;
        const unsigned n = 6;
        input.Append(&n, 4);
        NiStream stream;
        stream.m_uiNifFileVersion = 0x0a010072;
        stream.m_pkIstr = &input;
        stream.m_pkOstr = &output;
        owner->LoadBinary(stream);
        assert(cache.m_iNumControlPoints == 6 && cache.m_fLastTime == -1.f);
        int first, last;
        cache.ComputeBasisWeights(.5f, first, last);
        owner->SaveBinary(stream);
        assert(output.used == 4 && !std::memcmp(input.bytes, output.bytes, 4));
        stream.m_pkIstr = stream.m_pkOstr = nullptr;
    }

    NiPointer<NiObject> copy(owner->MakeClone(cloning));
    assert(copy && copy.m_pObject != owner.m_pObject);
    NiObject* registered = nullptr;
    assert(NiObject::LookupClone(owner.m_pObject, cloning, registered) && registered == copy.m_pObject);
    auto& clonedCache = static_cast<NiBSplineBasisData*>(copy.m_pObject)->GetBSplineBasis();
    assert(!std::memcmp(&clonedCache, &cache, sizeof(cache)));
    clonedCache.m_fLastTime = -2.f;
    assert(owner->IsEqual(copy.m_pObject) && cache.m_fLastTime == .5f);
    clonedCache.m_iNumControlPoints = 7;
    assert(!owner->IsEqual(copy.m_pObject));

    for (unsigned version : {0x05000005u, 0x05000006u, 0x0a010071u, 0x0a010072u}) {
        const unsigned group = 0xffffffffu;
        const unsigned legacy = version >= 0x05000006u && version < 0x0a010072u;
        SplineTransfer input, output;
        const unsigned n = 4;
        const float points[] = {1.f, -2.f, .5f, 4.f};
        const short compact[] = {-32767, 0, 9, 32767};
        if (legacy)
            input.Append(&group, 4);
        input.Append(&n, 4);
        input.Append(points, sizeof(points));
        input.Append(&n, 4);
        input.Append(compact, sizeof(compact));
        NiStream stream;
        stream.m_uiNifFileVersion = version;
        stream.m_pkIstr = &input;
        stream.m_pkOstr = &output;
        NiPointer<NiObject> object(NiBSplineData::CreateObject());
        auto* data = static_cast<NiBSplineData*>(object.m_pObject);
        assert(data && !data->m_pafControlPoints && !data->m_pasCompactControlPoints);
        assert(!data->m_uiControlPointCount && !data->m_uiCompactControlPointCount);
        assert(object->GetRTTI() == &NiBSplineData::ms_RTTI && !owner->IsEqual(data));
        assert(object->MakeClone(cloning) == data);
        object->LoadBinary(stream);
        auto* floats = data->m_pafControlPoints;
        auto* shorts = data->m_pasCompactControlPoints;
        assert(FnvMemory::Size(floats) >= 16 && FnvMemory::Size(shorts) >= 8);
        assert(data->m_uiControlPointCount == n && data->m_uiCompactControlPointCount == n);
        assert(!std::memcmp(points, floats, sizeof(points)) && !std::memcmp(compact, shorts, sizeof(compact)));
        object->SaveBinary(stream);
        assert(input.GetPosition() == input.used && output.GetPosition() == output.used);
        assert(input.calls == 4 + legacy && output.calls == 4 && output.used == 32);
        assert(!std::memcmp(output.bytes, input.bytes + legacy * 4, output.used));
        const unsigned widths[] = {4,4,4,2}, lengths[] = {4,16,4,8};
        for (unsigned i = 0; i < 4; ++i) {
            assert(input.widths[i + legacy] == widths[i] && output.widths[i] == widths[i]);
            assert(input.lengths[i + legacy] == lengths[i] && output.lengths[i] == lengths[i]);
        }
        NiBSplineData equalCounts{};
        equalCounts.m_uiControlPointCount = equalCounts.m_uiCompactControlPointCount = n;
        assert(object->IsEqual(&equalCounts));
        --equalCounts.m_uiCompactControlPointCount;
        assert(!object->IsEqual(&equalCounts));
        stream.m_pkIstr = stream.m_pkOstr = nullptr;
        object = static_cast<NiObject*>(nullptr);
        assert(!FnvMemory::Size(floats) && !FnvMemory::Size(shorts));
    }
}
