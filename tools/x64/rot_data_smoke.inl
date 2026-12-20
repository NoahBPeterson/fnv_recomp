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
        FnvKeys::Set(slot, FnvKeys::Allocate, NiTrackSampling::AllocateBasicRotation);
        FnvKeys::Set(slot, FnvKeys::Copy, NiTrackSampling::CopyFourComponentKey);
        FnvKeys::Set(slot, FnvKeys::Create, NiTrackSampling::LoadBasicRotation);
        FnvKeys::Set(slot, FnvKeys::Save, NiTrackSampling::SaveBasicRotation);
        FnvKeys::Set(slot, FnvKeys::Fill, NiTrackSampling::FillLinearOrStepRotation);
        FnvKeys::Set(slot, FnvKeys::Equal, Object_ForwardCall_00a2d680);
        FnvKeys::Set(slot, FnvKeys::Delete, NiStepPosKey_DeleteArray);
    }
    FnvKeys::RegisterTrack(row + NiAnimationKey::EULERKEY);
    const char* name = "NiRotData";
    assert(!FnvNif::FindFactory(name));
    assert(!NiStream::RegisterObjectLoader(name, NiRotData::CreateObject));
    assert(FnvNif::FindFactory(name) == NiRotData::CreateObject);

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

    NiPointer<NiRotData> clip(b);
    assert(second->GetRefCount() == 2);
    for (auto* source : {b, a}) {
        auto* src = reinterpret_cast<BasicRotationKey*>(source->m_pkKeys);
        // The stream copy snaps the original during save. The final keys
        // come from that original, not the copy whose loader clamps W.
        src[0].rotation[0] = 1.25f;
        src[0].rotation[1] = 1.e-8f;
        source->GetSequenceData(-2.f, 3.f, clip);
        assert(clip && clip.m_pObject != source && clip->GetRTTI() == &NiRotData::ms_RTTI);
        assert(clip->GetRefCount() == 1 && first->GetRefCount() == 1 && second->GetRefCount() == 1);
        assert(clip->m_eType == source->m_eType && clip->m_uiNumKeys == 2 && clip->m_ucKeySize == 20);
        auto* result = reinterpret_cast<BasicRotationKey*>(clip->m_pkKeys);
        assert(result != src && result[0].time == 0.f && result[1].time == 5.f);
        assert(src[0].rotation[1] == 0.f && result[0].rotation[0] == 1.25f);
        assert(!std::memcmp(result[0].rotation, src[0].rotation, sizeof(src[0].rotation)));
        assert(!std::memcmp(result[1].rotation, src[1].rotation, sizeof(src[1].rotation)));
        result[1].rotation[0] = 0.f;
        assert(src[1].rotation[0] == 0.75f);

        source->GetSequenceData(-1.f, 3.f, clip);
        assert(clip->m_uiNumKeys == 1 && clip->m_eType == source->m_eType);
        result = reinterpret_cast<BasicRotationKey*>(clip->m_pkKeys);
        assert(result->time == 4.f && result->rotation[0] == 0.75f);
        source->GetSequenceData(-1.f, 2.f, clip);
        assert(!clip->m_pkKeys && !clip->m_uiNumKeys && !clip->m_ucKeySize && clip->m_eType == NiAnimationKey::NOINTERP);
        assert(source->m_uiNumKeys == 2 && src[0].time == -2.f && src[1].time == 3.f);
    }

    a->SetKeys(nullptr, 0, NiAnimationKey::STEPKEY);
    assert(!FnvMemory::Size(replacement) && !a->m_pkKeys && !a->m_uiNumKeys);
    assert(a->m_eType == NiAnimationKey::NOINTERP && !a->m_ucKeySize);
    transfer(stream, *a, empty, true, 4);
    a->GetSequenceData(1.f, 2.f, clip);
    assert(clip && clip.m_pObject != a && clip->GetRefCount() == 1 && a->GetRefCount() == 1);
    assert(clip->IsEqual(a) && !clip->m_pkKeys && !clip->m_uiNumKeys);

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
    a->GetSequenceData(3.f, 4.f, clip);
    assert(clip->m_eType == NiAnimationKey::EULERKEY && clip->m_uiNumKeys == 1);
    auto* copied = reinterpret_cast<FnvKeys::EulerKey*>(clip->m_pkKeys);
    assert(copied != tracks && !copied->keys[1] && !copied->counts[1]);
    for (unsigned axis : {0u, 2u}) {
        assert(copied->keys[axis] && copied->keys[axis] != tracks->keys[axis]);
        assert(copied->counts[axis] == 1 && copied->types[axis] == tracks->types[axis]);
        assert(copied->strides[axis] == 8 && !copied->last[axis]);
        float pair[2];
        std::memcpy(pair, copied->keys[axis], sizeof(pair));
        assert(pair[0] == 1.f && pair[1] == (axis == 0 ? .25f : -.5f));
    }
    a->GetSequenceData(5.f, 6.f, clip);
    assert(clip->m_eType == NiAnimationKey::EULERKEY && clip->m_uiNumKeys == 1);
    copied = reinterpret_cast<FnvKeys::EulerKey*>(clip->m_pkKeys);
    for (unsigned axis = 0; axis < 3; ++axis)
        assert(!copied->counts[axis] && !copied->keys[axis] && !copied->strides[axis]);
    clip = static_cast<NiRotData*>(nullptr);
    transfer(stream, *a, euler, true, 44);
    const auto* mainBlock = block(tracks);
    const auto* x = block(tracks->keys[0]);
    const auto* z = block(tracks->keys[2]);
    const auto* other = block(b->m_pkKeys);
    first = static_cast<NiObject*>(nullptr);
    assert(!FnvMemory::Size(mainBlock) && !FnvMemory::Size(x) && !FnvMemory::Size(z));
    second = static_cast<NiObject*>(nullptr);
    assert(!FnvMemory::Size(other));
    NiStream::UnregisterObjectLoader(name);
    assert(!FnvNif::FindFactory(name));
    FnvKeys::registry = saved;
    std::puts("Win32 rotation sequences: stream copies, clipped linear/STEP, empty and nested Euler keys passed");
}
