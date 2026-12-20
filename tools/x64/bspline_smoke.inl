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
    unsigned widths[16]{}, lengths[16]{};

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
        assert(n == 1 && calls < sizeof(widths) / sizeof(widths[0]));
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

static void CheckSplineTransformStreams()
{
    for (bool packed : {false, true}) {
        auto create = packed ? NiBSplineCompTransformInterpolator::CreateObject
                             : NiBSplineTransformInterpolator::CreateObject;
        NiPointer<NiObject> owner(create()), other(create());
        auto* src = static_cast<NiBSplineTransformInterpolator*>(owner.m_pObject);
        auto* dst = static_cast<NiBSplineTransformInterpolator*>(other.m_pObject);
        src->m_spData = new NiBSplineData;
        src->m_spBasisData = new NiBSplineBasisData;
        SplineTransfer input, output;
        NiStream stream;
        stream.m_uiNifFileVersion = 0x14020007;
        assert(owner->RegisterStreamables(stream) && !owner->RegisterStreamables(stream));
        assert(stream.m_kObjects.m_uiSize == 3);
        assert(stream.GetLinkIDFromObject(src->m_spData.m_pObject) == 1);
        assert(stream.GetLinkIDFromObject(src->m_spBasisData.m_pObject) == 2);
        const float times[] = {-1.25f, 3.5f};
        const unsigned ids[] = {1, 2}, handles[] = {0x10005, 0xffff, 0x20128};
        const float pose[] = {1.f, -2.f, 3.f, .5f, -.5f, .5f, -.5f, 2.f};
        const float scales[] = {4.f, -9.f, 7.f, -12.f, .25f, 1.25f};
        input.Append(times, sizeof(times));
        input.Append(ids, sizeof(ids));
        input.Append(pose, sizeof(pose));
        input.Append(handles, sizeof(handles));
        if (packed)
            input.Append(scales, sizeof(scales));
        stream.m_pkIstr = &input;
        stream.m_pkOstr = &output;
        other->LoadBinary(stream);
        assert(dst->m_spData == src->m_spData && dst->m_spBasisData == src->m_spBasisData);
        assert(!std::memcmp(&dst->m_kTransformValue, pose, sizeof(pose)));
        for (unsigned short i = 0; i != 3; ++i)
            assert(dst->GetChannelHandle(i) == handles[i]);
        other->SaveBinary(stream);
        assert(input.used == (packed ? 84 : 60) && input.used == output.used);
        assert(input.calls == (packed ? 16 : 15) && input.calls == output.calls);
        for (unsigned i = 0; i < input.calls; ++i) {
            assert(input.widths[i] == 4 && output.widths[i] == 4);
            assert(input.lengths[i] == (i < 15 ? 4 : 24) && output.lengths[i] == input.lengths[i]);
        }
        assert(!std::memcmp(input.bytes, output.bytes, input.used));
        stream.m_pkIstr = stream.m_pkOstr = nullptr;

        NiViewerStringsArray lines(0, 2);
        other->GetViewerStrings(&lines);
        const char* labels[] = {"--- NiBSplineTransformInterpolator ---", "--- NiQuatTransform ---",
            "m_kTranslate", "m_kRotate", "m_fScale", "m_kTransCPHandle", "m_kRotCPHandle", "m_kScaleCPHandle",
            "--- NiBSplineCompTransformInterpolator ---"};
        const unsigned tail = packed ? 9 : 8;
        assert(lines.m_usSize > tail);
        for (unsigned i = 0; i < tail; ++i)
            assert(std::strstr(lines.m_pBase[lines.m_usSize - tail + i], labels[i]));
        for (unsigned i = 0; i < lines.m_usSize; ++i)
            _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }
}

// PC A58080/A58160: start, end, two link IDs. Single-channel splines then
// stream each scalar and the handle individually, and compact classes add
// exactly one 8-byte transfer of two floats.
template <unsigned N>
static void RoundTripSplineChannel(NiObject& owner, const float (&pose)[N], const float (&ranges)[2], bool packed)
{
    SplineTransfer input, output;
    NiStream stream;
    stream.m_uiNifFileVersion = 0x14020007;
    const float times[] = {2.f, 6.f};
    const unsigned ids[] = {0xffffffff, 0xffffffff}, handle = 0xffff;
    input.Append(times, sizeof(times));
    input.Append(ids, sizeof(ids));
    input.Append(pose, sizeof(pose));
    input.Append(&handle, sizeof(handle));
    if (packed)
        input.Append(ranges, sizeof(ranges));
    stream.m_pkIstr = &input;
    stream.m_pkOstr = &output;
    owner.LoadBinary(stream);
    owner.SaveBinary(stream);
    stream.m_pkIstr = stream.m_pkOstr = nullptr;
    constexpr unsigned words = 5 + N;
    assert(input.used == words * 4 + (packed ? 8 : 0) && output.used == input.used);
    assert(input.calls == words + (packed ? 1 : 0) && input.calls == output.calls);
    for (unsigned i = 0; i < input.calls; ++i) {
        assert(input.widths[i] == 4 && output.widths[i] == 4);
        assert(input.lengths[i] == (i == words ? 8 : 4) && output.lengths[i] == input.lengths[i]);
    }
    assert(!std::memcmp(input.bytes, output.bytes, input.used));
}

static void CheckSplineFloats()
{
    using Plain = NiBSplineFloatInterpolator;
    using Compact = NiBSplineCompFloatInterpolator;
    static_assert(sizeof(Plain) == 0x24 && sizeof(Compact) == 0x2c);
    for (bool packed : {false, true}) {
        auto create = packed ? Compact::CreateObject : Plain::CreateObject;
        NiPointer<NiObject> owner(create());
        auto* track = static_cast<Plain*>(owner.m_pObject);
        NiBSplineInterpolator& spline = *track;
        NiInterpolator& interp = spline;
        assert(owner->GetRTTI() == (packed ? &Compact::ms_RTTI : &Plain::ms_RTTI));
        assert(interp.IsFloatValueSupported() && spline.IsCompressed() == packed);
        assert(spline.GetChannelCount() == 1 && spline.GetDimension(0) == 1 && spline.GetDegree(0) == 3);
        assert(spline.GetDimension(1) == 0 && spline.GetDegree(1) == 0 && !spline.GetChannelPosed(1));
        spline.SetControlPointHandle(7, 1);
        assert(spline.GetChannelHandle(1) == 0xffff && spline.GetChannelHandle(0) == 0xffff);
        assert(spline.GetChannelPosed(0));
        if (packed)
            for (float f : static_cast<Compact*>(track)->m_afCompScalars)
                assert(f == FLT_MAX);

        const float value = -FLT_MAX, pose[] = {value}, ranges[] = {10.f, 2.f};
        RoundTripSplineChannel(*track, pose, ranges, packed);
        float out = 0.f;
        assert(interp.UpdateFloat(2.f, nullptr, out) && out == value && interp.m_fLastTime == 2.f);

        spline.m_spData = new NiBSplineData;
        spline.m_spBasisData = new NiBSplineBasisData;
        spline.m_spBasisData->GetBSplineBasis().m_iNumControlPoints = 4;
        auto& data = *spline.m_spData.m_pObject;
        const float floats[] = {-99.f, 1.f, 3.f, 5.f, 7.f};
        const short shorts[] = {0, -32767, -32767, -32767, 32767};
        data.m_uiControlPointCount = data.m_uiCompactControlPointCount = 5;
        data.m_pafControlPoints = static_cast<float*>(_NiMalloc_00aa1070(sizeof(floats)));
        data.m_pasCompactControlPoints = static_cast<short*>(_NiMalloc_00aa1070(sizeof(shorts)));
        std::memcpy(data.m_pafControlPoints, floats, sizeof(floats));
        std::memcpy(data.m_pasCompactControlPoints, shorts, sizeof(shorts));
        spline.SetControlPointHandle(1, 0);
        assert(spline.GetChannelHandle(0) == 1 && !spline.GetChannelPosed(0));
        assert(spline.vf56(0) == 4 && spline.vf61(0) == (packed ? 8 : 16));
        assert(interp.UpdateFloat(2.f, nullptr, out) && out == value); // Same-time cache.
        assert(interp.UpdateFloat(4.f, nullptr, out) && out == (packed ? 8.5f : 4.f));
        assert(interp.UpdateFloat(6.f, nullptr, out) && out == (packed ? 12.f : 7.f));

        TestContext cloning;
        NiPointer<NiObject> copy(owner->MakeClone(cloning));
        auto* dst = static_cast<Plain*>(copy.m_pObject);
        assert(dst != track && owner->IsEqual(dst) && dst->m_fLastTime == -FLT_MAX);
        assert(dst->m_spData == track->m_spData && dst->m_spBasisData.m_pObject != track->m_spBasisData.m_pObject);
        assert(dst->m_fFloatValue == out && dst->m_kFloatCPHandle == 1);
        if (packed)
            static_cast<Compact*>(dst)->m_afCompScalars[1] += 1.f;
        else
            dst->m_fFloatValue += 1.f;
        assert(!owner->IsEqual(dst));
        NiViewerStringsArray lines(0, 2);
        owner->GetViewerStrings(&lines);
        const unsigned end = lines.m_usSize - (packed ? 1 : 0);
        assert(end >= 3 && std::strstr(lines.m_pBase[end - 3], "--- NiBSplineFloatInterpolator ---"));
        assert(std::strstr(lines.m_pBase[end - 2], "m_fFloatValue"));
        assert(std::strstr(lines.m_pBase[end - 1], "m_kFloatCPHandle"));
        assert(!packed || std::strstr(lines.m_pBase[end], "--- NiBSplineCompFloatInterpolator ---"));
        for (unsigned i = 0; i < lines.m_usSize; ++i)
            _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }
}

static void CheckSplinePoints()
{
    using Plain = NiBSplinePoint3Interpolator;
    using Compact = NiBSplineCompPoint3Interpolator;
    static_assert(sizeof(Plain) == 0x2c && sizeof(Compact) == 0x34);
    for (bool packed : {false, true}) {
        auto create = packed ? Compact::CreateObject : Plain::CreateObject;
        NiPointer<NiObject> owner(create());
        auto* track = static_cast<Plain*>(owner.m_pObject);
        NiBSplineInterpolator& spline = *track;
        NiInterpolator& interp = spline;
        assert(owner->GetRTTI() == (packed ? &Compact::ms_RTTI : &Plain::ms_RTTI));
        assert(interp.IsPoint3ValueSupported() && spline.IsCompressed() == packed);
        assert(spline.GetChannelCount() == 1 && spline.GetDimension(0) == 3 && spline.GetDegree(0) == 3);
        assert(spline.GetDimension(1) == 0 && spline.GetDegree(1) == 0 && !spline.GetChannelPosed(1));
        spline.SetControlPointHandle(7, 1);
        assert(spline.GetChannelHandle(1) == 0xffff && spline.GetChannelHandle(0) == 0xffff);
        if (packed)
            for (float f : static_cast<Compact*>(track)->m_afCompScalars)
                assert(f == FLT_MAX);

        const float pose[] = {1.f, -2.f, 3.f}, ranges[] = {-2.f, 4.f};
        RoundTripSplineChannel(*track, pose, ranges, packed);
        NiPoint3 out;
        assert(spline.GetChannelPosed(0) && interp.UpdatePoint3(2.f, nullptr, out));
        assert(out.x == 1.f && out.y == -2.f && out.z == 3.f && interp.m_fLastTime == 2.f);

        spline.m_spData = new NiBSplineData;
        spline.m_spBasisData = new NiBSplineBasisData;
        spline.m_spBasisData->GetBSplineBasis().m_iNumControlPoints = 4;
        auto& data = *spline.m_spData.m_pObject;
        const float points[] = {-99.f, 1,4,-2, 3,6,-4, 5,8,-6, 7,10,-8};
        const short shorts[] = {0, -32767,32767,-32767, -32767,32767,-32767,
                                   32767,32767,-32767, 32767,32767,-32767};
        data.m_uiControlPointCount = data.m_uiCompactControlPointCount = 13;
        data.m_pafControlPoints = static_cast<float*>(_NiMalloc_00aa1070(sizeof(points)));
        data.m_pasCompactControlPoints = static_cast<short*>(_NiMalloc_00aa1070(sizeof(shorts)));
        std::memcpy(data.m_pafControlPoints, points, sizeof(points));
        std::memcpy(data.m_pasCompactControlPoints, shorts, sizeof(shorts));
        spline.SetControlPointHandle(1, 0);
        assert(!spline.GetChannelPosed(0) && spline.vf56(0) == 4 && spline.vf61(0) == (packed ? 24 : 48));
        assert(interp.UpdatePoint3(2.f, nullptr, out) && !std::memcmp(&out, pose, sizeof(pose)));
        assert(interp.UpdatePoint3(4.f, nullptr, out));
        assert(out.x == (packed ? -2.f : 4.f) && out.y == (packed ? 2.f : 7.f) && out.z == (packed ? -6.f : -5.f));
        assert(interp.UpdatePoint3(6.f, nullptr, out));
        assert(out.x == (packed ? 2.f : 7.f) && out.y == (packed ? 2.f : 10.f) && out.z == (packed ? -6.f : -8.f));
        TestContext cloning;
        NiPointer<NiObject> copy(owner->MakeClone(cloning));
        auto* dst = static_cast<Plain*>(copy.m_pObject);
        assert(dst != track && owner->IsEqual(dst) && dst->m_fLastTime == -FLT_MAX);
        assert(dst->m_spData == track->m_spData && dst->m_spBasisData.m_pObject != track->m_spBasisData.m_pObject);
        assert(!std::memcmp(&dst->m_kPoint3Value, &out, sizeof(out)) && dst->m_kPoint3CPHandle == 1);
        if (packed)
            static_cast<Compact*>(dst)->m_afCompScalars[0] += 1.f;
        else
            dst->m_kPoint3Value.z += 1.f;
        assert(!owner->IsEqual(dst));
    }
}

static void CheckSplineColors()
{
    using Plain = NiBSplineColorInterpolator;
    using Compact = NiBSplineCompColorInterpolator;
    static_assert(sizeof(Plain) == 0x34 && sizeof(Compact) == 0x3c);
    for (bool packed : {false, true}) {
        auto create = packed ? Compact::CreateObject : Plain::CreateObject;
        NiPointer<NiObject> owner(create());
        auto* track = static_cast<Plain*>(owner.m_pObject);
        NiBSplineInterpolator& spline = *track;
        NiInterpolator& interp = spline;
        assert(owner->GetRTTI() == (packed ? &Compact::ms_RTTI : &Plain::ms_RTTI));
        assert(interp.IsColorAValueSupported() && spline.IsCompressed() == packed);
        assert(spline.GetChannelCount() == 1 && spline.GetDimension(0) == 4 && spline.GetDegree(0) == 3);
        assert(spline.GetDimension(1) == 0 && spline.GetDegree(1) == 0 && !spline.GetChannelPosed(1));
        assert(spline.GetChannelPosed(0) && spline.GetChannelHandle(0) == 0xffff);
        if (packed)
            for (float f : static_cast<Compact*>(track)->m_afCompScalars)
                assert(f == FLT_MAX);
        const NiColorA& initial = track->m_kColorAValue;
        assert(initial.r == 0.f && initial.g == 0.f && initial.b == 0.f && initial.a == 0.f);

        // PC A51A60 copies RGBA and the control handle, not the trailing word.
        track->m_kBasisHandle = 0x180421;
        {
            TestContext direct;
            NiPointer<NiObject> target(create());
            auto* dst = static_cast<Plain*>(target.m_pObject);
            dst->m_kBasisHandle = 0xabcdef;
            track->CopyMembers(dst, direct);
            assert(dst->m_kBasisHandle == 0xabcdef && owner->IsEqual(dst));
            NiStream stream;
            assert(owner->RegisterStreamables(stream) && !owner->RegisterStreamables(stream));
            assert(stream.m_kObjects.m_uiSize == 1);
        }
        const float pose[] = {.5f, -2.f, 3.f, .125f}, ranges[] = {10.f, 2.f};
        RoundTripSplineChannel(*track, pose, ranges, packed);
        assert(track->m_kBasisHandle == 0x180421);
        NiColorA out;
        assert(interp.UpdateColorA(2.f, nullptr, out) && !std::memcmp(&out, pose, sizeof(pose)));
        assert(interp.m_fLastTime == 2.f);
        spline.m_spData = new NiBSplineData;
        spline.m_spBasisData = new NiBSplineBasisData;
        spline.m_spBasisData->GetBSplineBasis().m_iNumControlPoints = 4;
        auto& data = *spline.m_spData.m_pObject;
        const float colors[] = {-99.f, 1,4,-2,0, 3,6,-4,0, 5,8,-6,0, 7,10,-8,1};
        const short shorts[] = {0, -32767,32767,-32767,-32767, -32767,32767,-32767,-32767,
                                   32767,32767,-32767,-32767, 32767,32767,-32767,32767};
        data.m_uiControlPointCount = data.m_uiCompactControlPointCount = 17;
        data.m_pafControlPoints = static_cast<float*>(_NiMalloc_00aa1070(sizeof(colors)));
        data.m_pasCompactControlPoints = static_cast<short*>(_NiMalloc_00aa1070(sizeof(shorts)));
        std::memcpy(data.m_pafControlPoints, colors, sizeof(colors));
        std::memcpy(data.m_pasCompactControlPoints, shorts, sizeof(shorts));
        spline.SetControlPointHandle(1, 0);
        assert(!spline.GetChannelPosed(0) && spline.vf56(0) == 4 && spline.vf61(0) == (packed ? 32 : 64));
        assert(interp.UpdateColorA(2.f, nullptr, out) && !std::memcmp(&out, pose, sizeof(pose)));
        assert(interp.UpdateColorA(4.f, nullptr, out));
        assert(out.r == (packed ? 10.f : 4.f) && out.g == (packed ? 12.f : 7.f));
        assert(out.b == (packed ? 8.f : -5.f) && out.a == (packed ? 8.5f : .125f));
        TestContext cloning;
        NiPointer<NiObject> copy(owner->MakeClone(cloning));
        auto* dst = static_cast<Plain*>(copy.m_pObject);
        dst->m_kBasisHandle = 0xabcdef;
        assert(dst != track && owner->IsEqual(dst) && dst->m_fLastTime == -FLT_MAX);
        assert(dst->m_spData == track->m_spData && dst->m_spBasisData.m_pObject != track->m_spBasisData.m_pObject);
        assert(!std::memcmp(&dst->m_kColorAValue, &out, sizeof(out)) && dst->m_kColorACPHandle == 1);
        if (packed)
            static_cast<Compact*>(dst)->m_afCompScalars[0] += 1.f;
        else
            dst->m_kColorAValue.a += 1.f;
        assert(!owner->IsEqual(dst));
    }
}

static void CheckSplineTransforms()
{
    using Plain = NiBSplineTransformInterpolator;
    using Compact = NiBSplineCompTransformInterpolator;
    static_assert(sizeof(Plain) == 0x48 && sizeof(Compact) == 0x60);

    NiPointer<NiBSplineData> data(new NiBSplineData);
    NiPointer<NiBSplineBasisData> basis(new NiBSplineBasisData);
    basis->GetBSplineBasis().m_iNumControlPoints = 4;
    // Unaligned element handles and gaps distinguish the three channels.
    constexpr unsigned trans = 5, rot = 21, scale = 42, count = scale + 4;
    const unsigned handles[] = {trans, rot, scale}, dimensions[] = {3, 4, 1};
    auto* floats = static_cast<float*>(_NiMalloc_00aa1070(count * sizeof(float)));
    auto* shorts = static_cast<short*>(_NiMalloc_00aa1070(count * sizeof(short)));
    assert(floats && shorts);
    data->m_pafControlPoints = floats;
    data->m_pasCompactControlPoints = shorts;
    data->m_uiControlPointCount = data->m_uiCompactControlPointCount = count;
    std::memset(floats, 0, count * sizeof(float));
    std::memset(shorts, 0, count * sizeof(short));
    for (int i = 0; i < 4; ++i) {
        floats[trans + i*3] = 1.f + 2*i;
        floats[trans + i*3 + 1] = 4.f + 2*i;
        floats[trans + i*3 + 2] = -2.f - 2*i;
        floats[rot + i*4] = i < 2 ? .5f : 1.f;
        floats[rot + i*4 + 1] = .25f;
        floats[rot + i*4 + 2] = -.375f;
        floats[rot + i*4 + 3] = .125f;
        floats[scale + i] = 1.f + 2*i;

        shorts[trans + i*3] = i < 2 ? -32767 : 32767;
        shorts[trans + i*3 + 1] = 32767;
        shorts[trans + i*3 + 2] = -32767;
        shorts[rot + i*4] = 32767;
        shorts[rot + i*4 + 1] = i == 1 ? 32767 : 0;
        shorts[rot + i*4 + 2] = -32767;
        shorts[scale + i] = i == 3 ? 32767 : -32767;
    }

    {
        Plain explicitHandles(data.m_pObject, trans, rot, scale, basis.m_pObject);
        assert(data->GetRefCount() == 2 && basis->GetRefCount() == 2);
        for (unsigned short i = 0; i < 3; ++i)
            assert(explicitHandles.GetChannelHandle(i) == handles[i]);
    }
    assert(data->GetRefCount() == 1 && basis->GetRefCount() == 1);
    {
        NiPointer<NiObject> a(Plain::CreateObject()), b(Compact::CreateObject());
        assert(a && b && a->GetRTTI() == &Plain::ms_RTTI && b->GetRTTI() == &Compact::ms_RTTI);
        auto* plain = static_cast<Plain*>(a.m_pObject);
        auto* compact = static_cast<Compact*>(b.m_pObject);
        assert(!a->IsEqual(b.m_pObject));
        const float ranges[] = {-2.f, 4.f, .125f, .5f, 10.f, 2.f};
        for (float f : compact->m_afCompScalars)
            assert(f == FLT_MAX);
        std::memcpy(compact->m_afCompScalars, ranges, sizeof(ranges));

        for (Plain* track : {plain, static_cast<Plain*>(compact)}) {
            NiBSplineInterpolator& spline = *track;
            NiInterpolator& interp = spline;
            const bool packed = track == compact;
            assert(interp.IsTransformValueSupported() && spline.IsCompressed() == packed);
            assert(spline.GetChannelCount() == 3 && !spline.m_spData && !spline.m_spBasisData);
            assert(spline.m_fStartTime == FLT_MAX && spline.m_fEndTime == -FLT_MAX && interp.m_fLastTime == -FLT_MAX);
            for (unsigned short i = 0; i < 3; ++i) {
                assert(spline.GetDimension(i) == dimensions[i] && spline.GetDegree(i) == 3);
                assert(spline.GetChannelHandle(i) == 0xffff && !spline.GetChannelPosed(i));
                assert(!spline.vf56(i) && !spline.vf61(i));
            }
            spline.SetControlPointHandle(123, 3);
            assert(spline.GetChannelHandle(3) == 0xffff && !spline.GetDimension(3) && !spline.GetDegree(3));
            assert(!spline.GetChannelPosed(3) && !spline.vf56(3) && !spline.vf61(3));

            spline.m_fStartTime = 2.f;
            spline.m_fEndTime = 6.f;
            float begin = FLT_MAX, end = -FLT_MAX;
            interp.GetInterpolatorTimeRange(begin, end);
            assert(begin == 0.f && end == 0.f);
            interp.GetInterpolatorTimeRange(begin, end);
            assert(begin == 2.f && end == 6.f && !interp.CloneForTimeRange(3.f, 5.f));

            NiQuatTransform out;
            auto& cache = track->m_kTransformValue;
            assert(cache.m_kTranslate == -FLT_MAX && cache.y == -FLT_MAX && cache.z == -FLT_MAX);
            assert(cache.m_kRotate == -FLT_MAX && cache.qy == -FLT_MAX && cache.qz == -FLT_MAX);
            assert(cache.qw == -FLT_MAX && cache.m_fScale == -FLT_MAX);
            cache.m_kRotate = 1.f; // W alone is insufficient: the PC checks rotation X.
            for (float t : {-FLT_MAX, 2.f}) {
                out.m_fScale = 3.f;
                assert(!interp.UpdateTransform(t, nullptr, out) && interp.m_fLastTime == -FLT_MAX);
                assert(!std::memcmp(&out, &cache, sizeof(out)) && !spline.GetChannelPosed(1));
            }
            cache.qy = 0.f;
            assert(spline.GetChannelPosed(1) && interp.UpdateTransform(2.f, nullptr, out));
            assert(interp.m_fLastTime == 2.f && out.qy == 0.f);
            spline.m_spData = data;
            spline.m_spBasisData = basis;
            for (unsigned short i = 0; i < 3; ++i) {
                spline.SetControlPointHandle(handles[i], i);
                assert(spline.GetChannelHandle(i) == handles[i] && !spline.GetChannelPosed(i));
                assert(spline.vf56(i) == 4 && spline.vf61(i) == dimensions[i] * 4 * (packed ? 2 : 4));
            }

            assert(interp.UpdateTransform(4.f, nullptr, out) && interp.m_fLastTime == 4.f);
            assert(out.m_kTranslate == (packed ? -2.f : 4.f) && out.y == (packed ? 2.f : 7.f));
            assert(out.z == (packed ? -6.f : -5.f) && out.m_fScale == (packed ? 8.5f : 4.f));
            // Midpoint WXYZ before PC FastNormalize: (.625,.3125,-.375,.125)
            // or (.75,.25,-.375,.125). These exercise different refinement counts.
            assert(std::fabs(out.m_kRotate - (packed ? .77824867f : .84872293f)) < 2.e-6f);
            assert(std::fabs(out.qy - (packed ? .38912433f : .28290763f)) < 2.e-6f);
            assert(std::fabs(out.qz - (packed ? -.46694922f : -.42436147f)) < 2.e-6f);
            assert(std::fabs(out.qw - (packed ? .15564974f : .14145382f)) < 2.e-6f);
            assert(!std::memcmp(&out, &cache, sizeof(out)));

            // The cached value wins even if the source has changed. At the next
            // time, disabled channels stay posed and the enabled scale resamples.
            cache.y = 99.f;
            if (packed)
                compact->m_afCompScalars[4] = 20.f;
            assert(interp.UpdateTransform(4.f, nullptr, out) && out.y == 99.f);
            assert(out.m_fScale == (packed ? 8.5f : 4.f));
            spline.SetControlPointHandle(0xffff, 0);
            spline.SetControlPointHandle(0xffff, 1);
            assert(spline.GetChannelPosed(0) && spline.GetChannelPosed(1) && !spline.GetChannelPosed(2));
            assert(!spline.vf56(0) && !spline.vf61(1));
            assert(interp.UpdateTransform(6.f, nullptr, cache));
            assert(cache.y == 99.f && cache.qy == out.qy && cache.m_fScale == (packed ? 22.f : 7.f));
            spline.SetControlPointHandle(trans, 0);
            spline.SetControlPointHandle(rot, 1);
            spline.SetControlPointHandle(0xffff, 2);
            assert(spline.GetChannelPosed(2) && interp.UpdateTransform(2.f, nullptr, out));
            assert(out.m_kTranslate == (packed ? -6.f : 1.f) && out.m_fScale == (packed ? 22.f : 7.f));
            spline.SetControlPointHandle(scale, 2);
            if (packed)
                compact->m_afCompScalars[4] = ranges[4];
            assert(interp.UpdateTransform(4.f, nullptr, out) && out.y == (packed ? 2.f : 7.f));
        }

        assert(data->GetRefCount() == 3 && basis->GetRefCount() == 3);
        TestContext cloning;
        NiPointer<NiObject> copyA(a->MakeClone(cloning)), copyB(b->MakeClone(cloning));
        auto* cloned = static_cast<Plain*>(copyA.m_pObject);
        auto* compressed = static_cast<Compact*>(copyB.m_pObject);
        assert(cloned && compressed && cloned != plain && compressed != compact);
        assert(a->IsEqual(cloned) && b->IsEqual(compressed));
        assert(cloned->m_fLastTime == -FLT_MAX && compressed->m_fLastTime == -FLT_MAX);
        assert(!std::memcmp(compressed->m_afCompScalars, ranges, sizeof(ranges)));
        assert(cloned->m_spData.m_pObject == data.m_pObject && compressed->m_spData.m_pObject == data.m_pObject);
        auto* shared = cloned->m_spBasisData.m_pObject;
        assert(shared && shared != basis.m_pObject && shared == compressed->m_spBasisData.m_pObject);
        assert(shared->GetRefCount() == 2 && data->GetRefCount() == 5 && basis->GetRefCount() == 3);
        assert(a->CreateSharedClone(cloning) == cloned && b->CreateSharedClone(cloning) == compressed);
        NiObject* registered = nullptr;
        assert(NiObject::LookupClone(basis.m_pObject, cloning, registered) && registered == shared);
        assert(!NiObject::LookupClone(data.m_pObject, cloning, registered));
        assert(!NiObject::HasProcessedClone(plain, cloning));
        a->ProcessClone(cloning);
        assert(NiObject::HasProcessedClone(plain, cloning) && !NiObject::HasProcessedClone(compact, cloning));
        cloned->m_kScaleCPHandle = 0xffff;
        compressed->m_afCompScalars[5] += 1.f;
        assert(!a->IsEqual(cloned) && !b->IsEqual(compressed));
    }
    assert(data->GetRefCount() == 1 && basis->GetRefCount() == 1);
    data = static_cast<NiBSplineData*>(nullptr);
    assert(!FnvMemory::Size(floats) && !FnvMemory::Size(shorts));
}
