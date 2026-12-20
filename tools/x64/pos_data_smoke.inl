void checkPosDataStreams()
{
    static_assert(sizeof(NiPosData) == 0x18 && offsetof(NiPosData, m_uiNumKeys) == 8);
    static_assert(offsetof(NiPosData, m_pkKeys) == 0xc && offsetof(NiPosData, m_eType) == 0x10);
    static_assert(offsetof(NiPosData, m_ucKeySize) == 0x14);

    const auto saved = FnvKeys::registry;
    auto bind = [](NiAnimationKey::KeyType mode, unsigned char stride, auto load, auto save, auto fill, auto equal) {
        const unsigned slot = NiAnimationKey::POSKEY * FnvKeys::Modes + mode;
        FnvKeys::registry.registered[slot] = true;
        FnvKeys::registry.sizes[slot] = stride;
        FnvKeys::Set(slot, FnvKeys::Create, load);
        FnvKeys::Set(slot, FnvKeys::Save, save);
        FnvKeys::Set(slot, FnvKeys::Fill, fill);
        FnvKeys::Set(slot, FnvKeys::Equal, equal);
        FnvKeys::Set(slot, FnvKeys::Delete, NiStepPosKey_DeleteArray);
    };
    for (auto mode : {NiAnimationKey::LINKEY, NiAnimationKey::STEPKEY})
        bind(mode, sizeof(LinearPositionKey), NiTrackSampling::LoadBasicPosition, NiTrackSampling::SaveBasicPosition,
             NiNoInterp::Fill, Object_AreDataEqual_Thunk);
    bind(NiAnimationKey::BEZKEY, sizeof(BezierPositionKey), NiTrackSampling::LoadBezierPosition,
         NiTrackSampling::SaveBezierPosition, NiTrackSampling::FillBezierPosition, NiTrackSampling::EqualBezierPosition);
    bind(NiAnimationKey::TCBKEY, sizeof(TCBPositionKey), NiTrackSampling::LoadTCBPosition,
         NiTrackSampling::SaveTCBPosition, NiTrackSampling::FillTCBPosition, NiTrackSampling::EqualTCBPosition);

    NiPointer<NiObject> first(NiPosData::CreateObject()), second(NiPosData::CreateObject());
    auto* a = static_cast<NiPosData*>(first.m_pObject);
    auto* b = static_cast<NiPosData*>(second.m_pObject);
    assert(a && b && a != b && first->GetRefCount() == 1 && second->GetRefCount() == 1);
    assert(first->GetRTTI() == &NiPosData::ms_RTTI && first->GetRTTI()->m_pkBaseRTTI == &NiObject::ms_RTTI);
    assert(!std::strcmp(first->GetRTTI()->m_pcName, "NiPosData") && first->IsEqual(b));
    assert(!a->m_uiNumKeys && !a->m_pkKeys && a->m_eType == NiAnimationKey::NOINTERP && !a->m_ucKeySize);

    auto record = [](NiAnimationKey::KeyType mode) {
        Bytes bytes;
        put(bytes, 2u);
        put<unsigned>(bytes, mode);
        for (float f : {-2.f, 1.f, 2.f, 3.f}) put(bytes, f);
        if (mode == NiAnimationKey::BEZKEY)
            for (float f : {-.5f, -.25f, -.125f, 2.f, 4.f, 6.f}) put(bytes, f);
        if (mode == NiAnimationKey::TCBKEY)
            for (float f : {.5f, 0.f, 0.f}) put(bytes, f);
        for (float f : {3.f, 5.f, 8.f, 11.f}) put(bytes, f);
        if (mode == NiAnimationKey::BEZKEY)
            for (float f : {1.f, 2.f, 3.f, 4.f, 5.f, 6.f}) put(bytes, f);
        if (mode == NiAnimationKey::TCBKEY)
            for (float f : {0.f, .5f, .25f}) put(bytes, f);
        return bytes;
    };
    auto block = [](const NiPosData* data, NiAnimationKey::KeyType mode, unsigned stride) {
        assert(data->m_uiNumKeys == 2 && data->m_eType == mode && data->m_ucKeySize == stride && data->m_pkKeys);
        const auto* prefix = reinterpret_cast<const unsigned char*>(data->m_pkKeys) - sizeof(unsigned);
        assert(FnvMemory::Size(prefix) >= sizeof(unsigned) + 2 * stride);
        return prefix;
    };

    NiStream stream;
    const Bytes empty(4);
    transfer(stream, *a, empty, true, 4);
    const auto linear = record(NiAnimationKey::LINKEY);
    Bytes legacy(4, 0xff);
    legacy.insert(legacy.end(), linear.begin(), linear.end());
    stream.m_uiNifFileVersion = 0x0a010067;
    transfer(stream, *a, legacy, false, 44);
    stream.m_uiNifFileVersion = 0x14020007;
    const auto* old = block(a, NiAnimationKey::LINKEY, 16);
    transfer(stream, *a, linear, true, 40);
    assert(!first->IsEqual(b));
    transfer(stream, *b, linear, false, 40);
    const auto* other = block(b, NiAnimationKey::LINKEY, 16);
    assert(old != other && first->IsEqual(b));

    const auto step = record(NiAnimationKey::STEPKEY);
    transfer(stream, *a, step, false, 40);
    assert(!FnvMemory::Size(old) && !first->IsEqual(b));
    const auto* retained = block(a, NiAnimationKey::STEPKEY, 16);
    transfer(stream, *a, empty, false, 4);
    assert(block(a, NiAnimationKey::STEPKEY, 16) == retained);
    auto* detached = a->m_pkKeys;
    a->SetKeys(nullptr, 0, NiAnimationKey::STEPKEY);
    assert(FnvMemory::Size(retained) && !a->m_uiNumKeys && !a->m_pkKeys);
    assert(a->m_eType == NiAnimationKey::NOINTERP && !a->m_ucKeySize);
    b->ReplaceAnim(detached, 2, NiAnimationKey::STEPKEY);
    assert(!FnvMemory::Size(other) && block(b, NiAnimationKey::STEPKEY, 16) == retained);
    transfer(stream, *b, step, true, 40);

    const auto bezier = record(NiAnimationKey::BEZKEY);
    transfer(stream, *a, bezier, false, 88);
    transfer(stream, *b, bezier, false, 88);
    assert(!FnvMemory::Size(retained) && first->IsEqual(b));
    const auto* bezierBlock = block(a, NiAnimationKey::BEZKEY, 64);
    auto* curve = reinterpret_cast<BezierPositionKey*>(a->m_pkKeys);
    assert(curve[0].extra[0] == 7.f && curve[0].extra[5] == -7.f);
    curve[0].extra[0] = 99.f;
    assert(first->IsEqual(b));
    transfer(stream, *a, bezier, true, 88);
    curve[1].in.z += 1.f;
    assert(!first->IsEqual(b));

    const auto tcb = record(NiAnimationKey::TCBKEY);
    transfer(stream, *a, tcb, false, 64);
    assert(!FnvMemory::Size(bezierBlock));
    transfer(stream, *b, tcb, false, 64);
    const auto* left = block(a, NiAnimationKey::TCBKEY, 76);
    const auto* right = block(b, NiAnimationKey::TCBKEY, 76);
    // Only segment starts receive coefficients, but TCB equality checks every key.
    for (auto* owner : {a, b})
    {
        auto* keys = reinterpret_cast<TCBPositionKey*>(owner->m_pkKeys);
        assert(keys[0].outTangent.x == 2.f && keys[1].inTangent.x == 3.5f);
        assert(keys[0].quadratic.x == 4.5f && keys[0].cubic.z == -5.f);
        keys[1].quadratic = keys[1].cubic = A2B1D0Vec(0.f, 0.f, 0.f);
    }
    assert(first->IsEqual(b));
    reinterpret_cast<TCBPositionKey*>(a->m_pkKeys)[1].cubic.z = 7.f;
    assert(!first->IsEqual(b));
    transfer(stream, *a, tcb, true, 64);
    a->ReplaceAnim(nullptr, 0, NiAnimationKey::TCBKEY);
    assert(!FnvMemory::Size(left));
    transfer(stream, *a, empty, true, 4);
    second = static_cast<NiObject*>(nullptr);
    assert(!FnvMemory::Size(right));
    first = static_cast<NiObject*>(nullptr);
    FnvKeys::registry = saved;
}
