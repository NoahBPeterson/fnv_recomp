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
}
