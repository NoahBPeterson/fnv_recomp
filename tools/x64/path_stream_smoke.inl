void checkPathFrames()
{
    const auto saved = FnvKeys::registry;
    using Derivative = void (__cdecl*)(float, const NiAnimationKey*, const NiAnimationKey*, void*);
    auto bind = [](NiAnimationKey::KeyType mode, unsigned char stride, Derivative d1, Derivative d2) {
        const unsigned slot = NiAnimationKey::POSKEY * FnvKeys::Modes + mode;
        FnvKeys::registry.sizes[slot] = stride;
        FnvKeys::Set(slot, FnvKeys::Derivative1, d1);
        FnvKeys::Set(slot, FnvKeys::Derivative2, d2);
    };
    bind(NiAnimationKey::LINKEY, sizeof(PositionKeyInterpolator), NiLinPosKey_InterpolateD1, NiNoInterp::Position);
    bind(NiAnimationKey::STEPKEY, sizeof(PositionKeyInterpolator), NiStepPosKey_InterpolateD1, NiNoInterp::Position);
    bind(NiAnimationKey::BEZKEY, sizeof(BezierPositionKey), NiBezPosKey_InterpolateD1, NiBezPosKey_InterpolateD2);
    bind(NiAnimationKey::TCBKEY, sizeof(TCBPositionKey), NiTCBPosKey_InterpolateD1, NiTCBPosKey_InterpolateD2);
    auto set = [](auto mode, auto sample, auto curve) {
        const unsigned slot = NiAnimationKey::POSKEY * FnvKeys::Modes + mode;
        FnvKeys::Set(slot, FnvKeys::Interpolate, sample);
        FnvKeys::Set(slot, FnvKeys::Curvature, curve);
    };
    set(NiAnimationKey::LINKEY, NiLinPosKey_Interpolate, NiNoInterp::Curvature);
    set(NiAnimationKey::STEPKEY, NiStepPosKey_Interpolate, NiNoInterp::Curvature);
    set(NiAnimationKey::BEZKEY, NiBezPosKey_Interpolate, NiBezPosKey_ComputeMaxCurvature);
    set(NiAnimationKey::TCBKEY, NiTCBPosKey_Interpolate, NiTCBPosKey_ComputeMaxCurvature);

    constexpr PointStorage x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, nx{-1, 0, 0}, ny{0, -1, 0}, nz{0, 0, -1};
    auto expect = [](NiPathInterpolator& path, unsigned first, unsigned second, float t,
                     PointStorage a, PointStorage b, PointStorage c) {
        NiMatrix3 frame = NiMatrix3::ZERO;
        path.CalcRefFrame(first, second, t, &frame);
        const PointStorage columns[] = {a, b, c};
        for (unsigned i = 0; i < 3; ++i)
        {
            assert(std::fabs(frame.m_pEntry[0][i] - columns[i].x) < 1.e-5f);
            assert(std::fabs(frame.m_pEntry[1][i] - columns[i].y) < 1.e-5f);
            assert(std::fabs(frame.m_pEntry[2][i] - columns[i].z) < 1.e-5f);
        }
    };
    NiPathInterpolator absent;
    expect(absent, 0, 0, 0.f, x, y, z);
    NiPointer<NiPosData> data(new NiPosData{});
    NiPathInterpolator path(data.m_pObject);
    PositionKeyInterpolator points[4]{};
    for (unsigned i = 0; i < 4; ++i)
    {
        points[i].m_fTime = float(i);
        auto& p = points[i].m_kPositionValue;
        p.x = i >= 1 ? 1.f : 0.f;
        p.y = i >= 2 ? 1.f : 0.f;
        p.z = i >= 3 ? 1.f : 0.f;
    }
    data->SetKeys(points, 1, NiAnimationKey::LINKEY);
    path.m_uFlags = 0x44;
    path.m_sFollowAxis = 2;
    expect(path, 0, 0, 0.f, x, y, z);
    data->SetKeys(points, 4, NiAnimationKey::LINKEY);
    expect(path, 0, 1, .5f, nz, ny, nx);
    path.m_sFollowAxis = 0;
    path.m_uFlags = 0;
    expect(path, 2, 3, .5f, z, {}, {});
    path.m_uFlags = 4;
    expect(path, 2, 3, .5f, z, y, nx);
    data->SetKeys(points, 3, NiAnimationKey::STEPKEY);
    expect(path, 0, 1, .5f, nx, ny, z);
    assert(path.GenPathInterp(0, 1, .999f).x == 0.f);
    assert(path.GenPathInterp(0, 1, 1.f).x == 1.f);

    // Smoothing blends the normals, retaining the original tangent and the raw cross product.
    data->SetKeys(points, 3, NiAnimationKey::LINKEY);
    path.m_fSmoothing = .25f;
    constexpr float s = .70710678f;
    expect(path, 0, 1, 1.f, x, {-s, s, 0}, {0, 0, s});
    expect(path, 1, 2, 0.f, y, {-s, s, 0}, {0, 0, s});
    expect(path, 1, 2, 1.f, y, {-s, s, 0}, {0, 0, s});
    path.m_uFlags = 6;
    expect(path, 1, 2, 1.f, y, nx, z);

    // p(t) = (2t, t^2 + t^3, 0). Curvature at the start is 1 under the PC's |v x a| / |v|^2 rule.
    BezierPositionKey curve[2]{};
    curve[0].out.x = 2.f;
    curve[0].extra[1] = curve[0].extra[4] = 1.f;
    curve[1].time = 1.f;
    curve[1].pos = {2.f, 2.f, 0.f};
    curve[1].in = {2.f, 5.f, 0.f};
    data->SetKeys(reinterpret_cast<PositionKeyInterpolator*>(curve), 2, NiAnimationKey::BEZKEY);
    path.m_fSmoothing = 0.f;
    auto checkCubic = [&] {
        const auto mid = path.GenPathInterp(0, 1, .5f);
        assert(mid.x == 1.f && mid.y == .375f && mid.z == 0.f);
        const FnvKeys::View<decltype(&NiNoInterp::Curvature)> curveFn{
            FnvKeys::Curvature, NiAnimationKey::POSKEY * FnvKeys::Modes};
        const auto measure = curveFn[data->m_eType];
        assert(measure(data->m_pkKeys, 1) == 0.f);
        // Maximum over the PC's 21 samples is at j=6, where t=.3.
        const float expected = 2.f * 3.8f / (4.f + .87f * .87f);
        assert(std::fabs(measure(data->m_pkKeys, 2) - expected) < 1.e-5f);
    };
    checkCubic();
    const float q = 1.f / std::sqrt(113.f);
    expect(path, 0, 1, .5f, {8 * q, 7 * q, 0}, {7 * q, -8 * q, 0}, nz);
    path.m_uFlags = 0x0c;
    path.m_fMaxBankAngle = 1.57079633f;
    path.m_fPathLength = .5f;
    expect(path, 0, 1, 0.f, x, z, ny);
    path.m_fPathLength = 2.f;
    path.m_eBankDir = -1;
    path.m_sFollowAxis = 1;
    expect(path, 0, 1, 0.f, {0, .6f, .8f}, x, {0, .8f, -.6f});

    // Same polynomial as the Bézier test, but the TCB coefficients start 12 bytes later.
    TCBPositionKey tcb[2]{};
    tcb[0].value = {0.f, 0.f, 0.f};
    tcb[0].outTangent = {2.f, 0.f, 0.f};
    tcb[0].quadratic = {0.f, 1.f, 0.f};
    tcb[0].cubic = {0.f, 1.f, 0.f};
    tcb[1].time = 1.f;
    data->SetKeys(reinterpret_cast<PositionKeyInterpolator*>(tcb), 2, NiAnimationKey::TCBKEY);
    checkCubic();
    path.m_uFlags = 4;
    path.m_sFollowAxis = 0;
    expect(path, 0, 1, .5f, {8 * q, 7 * q, 0}, {7 * q, -8 * q, 0}, nz);

    data->SetKeys(nullptr, 0, NiAnimationKey::NOINTERP);
    FnvKeys::registry = saved;
}

void checkPathStreams()
{
    static_assert(sizeof(NiPathInterpolator) == 0x5c);
    static_assert(offsetof(NiPathInterpolator, m_uFlags) == 0x0c);
    static_assert(offsetof(NiPathInterpolator, m_spPathData) == 0x18);
    static_assert(offsetof(NiPathInterpolator, m_spPctData) == 0x1c);
    static_assert(offsetof(NiPathInterpolator, m_pfPartialLength) == 0x20);
    static_assert(offsetof(NiPathInterpolator, m_sFollowAxis) == 0x30);
    static_assert(offsetof(NiPathInterpolator, m_eBankDir) == 0x38);
    static_assert(offsetof(NiPathInterpolator, m_kRotation) == 0x3c);
    static_assert(offsetof(NiPathInterpolator, m_kPosition) == 0x4c);
    static_assert(offsetof(NiPathInterpolator, m_fLast) == 0x58);

    NiPointer<NiPosData> position(new NiPosData{});
    NiPointer<NiFloatData> percent(new NiFloatData);
    {
        NiPointer<NiPathInterpolator> source(new NiPathInterpolator(position.m_pObject, percent.m_pObject));
        assert(position->GetRefCount() == 2 && percent->GetRefCount() == 2);
        NiStream stream;
        assert(source->RegisterStreamables(stream) && !source->RegisterStreamables(stream));
        assert(stream.GetLinkIDFromObject(source.m_pObject) == 0);
        assert(stream.GetLinkIDFromObject(position.m_pObject) == 1 && position->GetRefCount() == 3);
        assert(stream.GetLinkIDFromObject(percent.m_pObject) == 2 && percent->GetRefCount() == 3);

        NiPointer<NiObject> owner(NiPathInterpolator::CreateObject());
        auto* path = static_cast<NiPathInterpolator*>(owner.m_pObject);
        assert(path && !path->m_spPathData && !path->m_spPctData && !path->m_pfPartialLength);
        assert(path->m_uFlags == 3 && path->m_eBankDir == 1 && !path->m_sFollowAxis);
        assert(!path->m_uiPathKeyCount && !path->m_uiPercentKeyCount);
        assert(path->m_fLastTime == -FLT_MAX && path->m_fLast == -FLT_MAX);
        assert(!path->m_fMaxBankAngle && !path->m_fSmoothing && !path->m_fPathLength && path->m_fTotalLength == -1.f);
        assert(!std::memcmp(&path->m_kRotation, &NiInterpolator::INVALID_QUATERNION, sizeof(NiQuaternion)));
        assert(!std::memcmp(&path->m_kPosition, &NiInterpolator::INVALID_POINT3, sizeof(NiPoint3)));

        NiKeyBasedInterpolator& item = *path;
        assert(item.IsTransformValueSupported() && item.GetKeyChannelCount() == 2);
        assert(item.GetKeyContent(0) == NiAnimationKey::POSKEY && item.GetKeyContent(1) == NiAnimationKey::FLOATKEY);
        assert(item.GetKeyContent(0xffff) == NiAnimationKey::NUMKEYCONTENTS);
        for (unsigned short channel : {0, 1, 0xffff})
        {
            assert(!item.GetColorKeyCount(channel) && item.GetKeyType(channel) == NiAnimationKey::NOINTERP);
            assert(!item.GetColorKeySize(channel) && !item.GetChannelKeys(channel) && !item.GetChannelPosed(channel));
        }

        auto record = [](unsigned short flags, unsigned posID, unsigned pctID) {
            Bytes bytes;
            put(bytes, flags);
            put(bytes, -1);
            put(bytes, .75f);
            put(bytes, .125f);
            put<short>(bytes, 2);
            put(bytes, posID);
            put(bytes, pctID);
            assert(bytes.size() == 24);
            return bytes;
        };
        constexpr unsigned none = 0xffffffffu;
        auto roundTrip = [&](unsigned posID, unsigned pctID) {
            const auto cursor = stream.m_uiLinkIndex;
            auto* oldPosition = path->m_spPathData;
            auto* oldPercent = path->m_spPctData;
            transfer(stream, item, record(0x22, posID, pctID), false, 24);
            assert(path->m_uFlags == 0x22 && path->m_eBankDir == -1 && path->m_sFollowAxis == 2);
            assert(path->m_fMaxBankAngle == .75f && path->m_fSmoothing == .125f);
            assert(path->m_spPathData == oldPosition && path->m_spPctData == oldPercent);
            assert(stream.m_uiLinkIndex == cursor && stream.m_kLinkIDs.m_uiUsed == cursor + 2);
            assert(stream.m_kLinkIDs.m_pBase[cursor] == posID && stream.m_kLinkIDs.m_pBase[cursor + 1] == pctID);

            item.LinkObject(stream);
            assert(stream.m_uiLinkIndex == cursor + 2 && path->m_uFlags == 0x23);
            assert(path->m_spPathData == (posID == none ? nullptr : position.m_pObject));
            assert(path->m_spPctData == (pctID == none ? nullptr : percent.m_pObject));
            assert(position->GetRefCount() == 3u + (posID != none));
            assert(percent->GetRefCount() == 3u + (pctID != none));
            transfer(stream, item, record(0x23, posID, pctID), true, 24);
        };
        roundTrip(1, 2);
        roundTrip(1, 2);
        roundTrip(1, none);
        roundTrip(none, 2);
        roundTrip(none, none);
        roundTrip(1, 2);

        // Link a straight segment followed by the bend from checkPathFrames.
        // The stored banking scale must come from the second segment.
        constexpr unsigned bezier = FnvKeys::Modes * NiAnimationKey::POSKEY + NiAnimationKey::BEZKEY;
        auto& curvature = FnvKeys::registry.functions[FnvKeys::Curvature][bezier];
        const auto oldCurvature = curvature;
        FnvKeys::Set(bezier, FnvKeys::Curvature, NiBezPosKey_ComputeMaxCurvature);
        BezierPositionKey bend[3]{};
        bend[0].time = -1.f;
        bend[0].pos.x = -2.f;
        bend[0].out.x = bend[1].in.x = bend[1].out.x = 2.f;
        bend[1].extra[1] = bend[1].extra[4] = 1.f;
        bend[2].time = 1.f;
        bend[2].pos = {2.f, 2.f, 0.f};
        bend[2].in = {2.f, 5.f, 0.f};
        position->m_pkKeys = reinterpret_cast<PositionKeyInterpolator*>(bend);
        position->m_uiNumKeys = 3;
        position->m_eType = NiAnimationKey::BEZKEY;
        position->m_ucKeySize = sizeof(bend[0]);
        roundTrip(1, 2);
        assert(std::fabs(path->m_fPathLength - 1.59768f) < 1.e-5f);
        curvature = oldCurvature;

        // The position track does not contribute to the playback interval.
        PositionKeyInterpolator points[3]{};
        points[0].m_fTime = -20.f;
        points[1].m_fTime = 5.f;
        points[2].m_fTime = 40.f;
        for (unsigned i = 0; i < 3; ++i)
        {
            auto& p = points[i].m_kPositionValue;
            p.x = i ? 3.f : 0.f;
            p.y = i ? 4.f : 0.f;
            p.z = i == 2 ? 12.f : 0.f;
        }
        position->m_pkKeys = points;
        position->m_uiNumKeys = 3;
        position->m_eType = NiAnimationKey::LINKEY;
        position->m_ucKeySize = sizeof(points[0]);
        assert(item.GetColorKeyCount(0) == 3 && item.GetKeyType(0) == NiAnimationKey::LINKEY);
        assert(item.GetColorKeySize(0) == 16 && item.GetChannelKeys(0) == points && item.GetKeyAt(1, 0) == points + 1);
        float begin = -1.f, end = -1.f;
        item.GetInterpolatorTimeRange(begin, end);
        assert(begin == 0.f && end == 0.f);

        FnvKeys::RegisterTrack(NiAnimationKey::STEPKEY);
        auto allocate = FnvKeys::FloatOp<void* (*)(unsigned)>(FnvKeys::Allocate, NiAnimationKey::STEPKEY);
        auto* keys = static_cast<TimedAnimationKey*>(allocate(2));
        const float fields[] = {2.f, 0.f, 7.f, 1.f};
        std::memcpy(keys, fields, sizeof(fields));
        percent->ReplaceAnim(keys, 2, NiAnimationKey::STEPKEY);
        assert(item.GetColorKeyCount(1) == 2 && item.GetKeyType(1) == NiAnimationKey::STEPKEY);
        assert(item.GetColorKeySize(1) == 8 && item.GetChannelKeys(1) == static_cast<void*>(keys));
        assert(!item.GetChannelPosed(0) && !item.GetChannelPosed(1));
        item.GetInterpolatorTimeRange(begin, end);
        assert(begin == 2.f && end == 7.f);
        constexpr unsigned linear = FnvKeys::Modes * NiAnimationKey::POSKEY + NiAnimationKey::LINKEY;
        auto& sample = FnvKeys::registry.functions[FnvKeys::Interpolate][linear];
        auto& derivative = FnvKeys::registry.functions[FnvKeys::Derivative1][linear];
        const auto oldSample = sample, oldDerivative = derivative;
        FnvKeys::Set(linear, FnvKeys::Interpolate, NiLinPosKey_Interpolate);
        FnvKeys::Set(linear, FnvKeys::Derivative1, NiLinPosKey_InterpolateD1);
        assert(path->GetFollow());
        const auto midpoint = path->GenPathInterp(0, 1, .5f);
        assert(midpoint.x == 1.5f && midpoint.y == 2.f && midpoint.z == 0.f);
        assert(path->GenPathInterp(1, 2, .25f).z == 3.f);
        path->SetConstantVelocityData();
        auto* lengths = path->m_pfPartialLength;
        assert(path->m_uFlags == 0x22 && FnvMemory::Size(lengths) >= 3 * sizeof(float));
        assert(lengths[0] == 0.f && std::fabs(lengths[1] - 5.f) < 1.e-5f);
        assert(std::fabs(lengths[2] - 17.f) < 1.e-5f && path->m_fTotalLength == lengths[2]);
        auto locate = [&](float pct, unsigned index, float expected) {
            unsigned first = ~0u, second = ~0u;
            float t = -1.f;
            path->GetPercentLoc(pct, first, second, t);
            assert(first == index && second == index + 1 && std::fabs(t - expected) < 1.e-5f);
        };
        locate(0.f, 0, 0.f);
        locate(1.f, 1, 1.f);
        locate(2.5f / 17.f, 0, .5f);
        locate(11.f / 17.f, 1, .5f);
        locate(-6.f / 17.f, 1, .5f);
        locate(28.f / 17.f, 1, .5f);
        points[2].m_kPositionValue.z = 0.f;
        assert(std::fabs(path->CalcTotalLength() - 17.f) < 1.e-5f && path->m_pfPartialLength == lengths);
        sample = oldSample;
        derivative = oldDerivative;
        owner = static_cast<NiObject*>(nullptr);
        assert(!FnvMemory::Size(lengths));
        assert(position->GetRefCount() == 3 && percent->GetRefCount() == 3);
        position->m_pkKeys = nullptr;
        position->m_uiNumKeys = 0;
    }
    assert(position->GetRefCount() == 1 && percent->GetRefCount() == 1);
    checkPathFrames();
}
