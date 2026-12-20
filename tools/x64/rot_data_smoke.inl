void checkRotDataStreams()
{
    static_assert(sizeof(NiRotData) == 0x18 && offsetof(NiRotData, m_uiNumKeys) == 8);
    static_assert(offsetof(NiRotData, m_pkKeys) == 0xc && offsetof(NiRotData, m_eType) == 0x10);
    static_assert(offsetof(NiRotData, m_ucKeySize) == 0x14);

    const auto saved = FnvKeys::registry;
    constexpr unsigned row = NiAnimationKey::ROTKEY * FnvKeys::Modes;
    for (auto type : {NiAnimationKey::LINKEY, NiAnimationKey::STEPKEY})
    {
        FnvKeys::RegisterTrack(type);
        const unsigned slot = row + type;
        FnvKeys::registry.registered[slot] = true;
        FnvKeys::registry.sizes[slot] = sizeof(BasicRotationKey);
        FnvKeys::Set(slot, FnvKeys::Create, NiTrackSampling::LoadBasicRotation);
        FnvKeys::Set(slot, FnvKeys::Save, NiTrackSampling::SaveBasicRotation);
        FnvKeys::Set(slot, FnvKeys::Fill, NiTrackSampling::FillLinearOrStepRotation);
        FnvKeys::Set(slot, FnvKeys::Equal, Object_ForwardCall_00a2d680);
        FnvKeys::Set(slot, FnvKeys::Delete, NiStepPosKey_DeleteArray);
    }
    FnvKeys::RegisterTrack(row + NiAnimationKey::EULERKEY);

    NiPointer<NiObject> first(NiRotData::CreateObject()), second(NiRotData::CreateObject());
    auto* a = static_cast<NiRotData*>(first.m_pObject);
    auto* b = static_cast<NiRotData*>(second.m_pObject);
    assert(a && b && a != b && first->GetRefCount() == 1 && second->GetRefCount() == 1);
    assert(first->GetRTTI() == &NiRotData::ms_RTTI && first->GetRTTI()->m_pkBaseRTTI == &NiObject::ms_RTTI);
    assert(!std::strcmp(first->GetRTTI()->m_pcName, "NiRotData") && first->IsEqual(b));
    assert(!a->m_pkKeys && !a->m_uiNumKeys && a->m_eType == NiAnimationKey::NOINTERP && !a->m_ucKeySize);

    NiStream stream;
    const Bytes empty(4);
    transfer(stream, *a, empty, true, 4);
    auto basic = [](unsigned mode, bool filled) {
        Bytes bytes;
        put(bytes, 2u);
        put(bytes, mode);
        for (float f : {-2.f, filled ? 1.f : 1.25f, filled ? 0.f : 1e-8f, .125f, .25f, 3.f})
            put(bytes, f);
        for (float f : {.75f, .5f, .25f, .125f})
            put(bytes, filled ? f : -f);
        return bytes;
    };
    auto block = [](const void* keys) {
        assert(keys);
        const auto* prefix = static_cast<const unsigned char*>(keys) - sizeof(unsigned);
        assert(FnvMemory::Size(prefix));
        return prefix;
    };

    // Older input still has both a base group ID and an explicit rotation mode.
    const auto linear = basic(NiAnimationKey::LINKEY, false);
    Bytes legacy(4, 0xff);
    legacy.insert(legacy.end(), linear.begin(), linear.end());
    stream.m_uiNifFileVersion = 0x0a010067;
    transfer(stream, *a, legacy, false, 52);
    stream.m_uiNifFileVersion = 0x14020007;
    assert(a->m_uiNumKeys == 2 && a->m_eType == NiAnimationKey::LINKEY && a->m_ucKeySize == 20);
    const auto* old = block(a->m_pkKeys);
    auto* keys = reinterpret_cast<BasicRotationKey*>(a->m_pkKeys);
    assert(keys[0].rotation[0] == 1.f && keys[0].rotation[1] == 1e-8f);
    assert(keys[1].time == 3.f && keys[1].rotation[0] == .75f && keys[1].rotation[3] == .125f);
    assert(!first->IsEqual(b));
    transfer(stream, *b, linear, false, 48);
    assert(a->m_pkKeys != b->m_pkKeys && first->IsEqual(b));
    keys[1].time = 4.f;
    assert(!first->IsEqual(b));
    keys[1].time = 3.f;
    const auto snapped = basic(NiAnimationKey::LINKEY, true);
    transfer(stream, *a, snapped, true, 48);
    assert(keys[0].rotation[1] == 0.f && !first->IsEqual(b));
    transfer(stream, *b, snapped, true, 48);
    assert(first->IsEqual(b));

    const auto step = basic(NiAnimationKey::STEPKEY, true);
    transfer(stream, *a, step, false, 48);
    assert(!FnvMemory::Size(old) && a->m_eType == NiAnimationKey::STEPKEY && !first->IsEqual(b));
    const auto* replacement = block(a->m_pkKeys);
    transfer(stream, *a, empty, false, 4);
    assert(block(a->m_pkKeys) == replacement);
    transfer(stream, *a, step, true, 48);
    a->SetKeys(nullptr, 0, NiAnimationKey::STEPKEY);
    assert(!FnvMemory::Size(replacement) && !a->m_pkKeys && !a->m_uiNumKeys);
    assert(a->m_eType == NiAnimationKey::NOINTERP && !a->m_ucKeySize);
    transfer(stream, *a, empty, true, 4);

    Bytes euler;
    put(euler, 1u);
    put<unsigned>(euler, NiAnimationKey::EULERKEY);
    for (auto axis : {NiAnimationKey::LINKEY, NiAnimationKey::NOINTERP, NiAnimationKey::STEPKEY})
    {
        put(euler, axis == NiAnimationKey::NOINTERP ? 0u : 1u);
        if (axis != NiAnimationKey::NOINTERP)
        {
            put<unsigned>(euler, axis);
            put(euler, 4.f);
            put(euler, axis == NiAnimationKey::LINKEY ? .25f : -.5f);
        }
    }
    transfer(stream, *a, euler, false, 44);
    transfer(stream, *a, euler, true, 44);
    assert(a->m_eType == NiAnimationKey::EULERKEY && a->m_uiNumKeys == 1 && a->m_ucKeySize == sizeof(FnvKeys::EulerKey));
    auto* tracks = reinterpret_cast<FnvKeys::EulerKey*>(a->m_pkKeys);
    assert(tracks->keys[0] && !tracks->keys[1] && tracks->keys[2]);
    const auto* mainBlock = block(tracks);
    const auto* x = block(tracks->keys[0]);
    const auto* z = block(tracks->keys[2]);
    const auto* other = block(b->m_pkKeys);
    first = static_cast<NiObject*>(nullptr);
    assert(!FnvMemory::Size(mainBlock) && !FnvMemory::Size(x) && !FnvMemory::Size(z));
    second = static_cast<NiObject*>(nullptr);
    assert(!FnvMemory::Size(other));
    FnvKeys::registry = saved;
}
