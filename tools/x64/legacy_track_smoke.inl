#include "ni_target_fixture.inl"

// Isolate the legacy converter operations from scene traversal and target changes.
namespace {
void CheckLegacySettings()
{
    ControllerFixture<> src{}, dst{};
    for (unsigned low = 0; low < 32; ++low) {
        src.m_uiObjectFlags = static_cast<unsigned short>(0x5a40 | low);
        src.m_fFrequency = -2.f;
        src.m_fLoKeyTime = -7.5f;
        src.m_fHiKeyTime = 9.f;
        src.m_fPhase = 42.f;
        dst.m_uiObjectFlags = static_cast<unsigned short>(0xa5a0 | (low ^ 31));
        dst.m_fFrequency = dst.m_fLoKeyTime = dst.m_fHiKeyTime = 0.f;
        dst.m_fPhase = -1.25f;
        dst.m_fStartTime = 17.f;
        dst.m_fLastTime = 13.f;
        CopyControllerSettings(&src, &dst);
        assert(dst.m_uiObjectFlags == (0xa5a0 | low) && src.m_uiObjectFlags == (0x5a40 | low));
        assert(dst.m_fFrequency == -2.f && dst.m_fLoKeyTime == -7.5f && dst.m_fHiKeyTime == 9.f);
        assert(dst.m_fPhase == -1.25f && dst.m_fStartTime == 17.f && dst.m_fLastTime == 13.f);

        // A424E0 rereads Active after assigning the animation type.
        CopyControllerSettings(&src, &src);
        const unsigned alias = (low & 1) ? (low & ~8u) : (low | 8u);
        assert(src.m_uiObjectFlags == (0x5a40 | alias) && src.m_fPhase == 42.f);
    }
}

void CheckSingleControllerCopy()
{
    TestContext context;
    NiSingleInterpController source{}, first{}, second{}, empty{};
    NiPointer<NiInterpolator> old(new NiPoint3Interpolator);
    NiPointer<NiInterpolator> original(new NiPoint3Interpolator);
    first.SetInterpolator(old.m_pObject, 0);
    assert(old->GetRefCount() == 2);
    empty.CopyMemberData(&first, context);
    assert(first.m_spInterpolator == old && old->GetRefCount() == 2);

    source.SetInterpolator(original.m_pObject, 0);
    source.m_fFrequency = -3.f;
    source.CopyMemberData(&first, context);
    NiInterpolator* cloned = first.m_spInterpolator.m_pObject;
    assert(cloned && cloned != original.m_pObject && first.m_fFrequency == -3.f);
    assert(old->GetRefCount() == 1 && cloned->GetRefCount() == 1);
    NiObject* mapped = nullptr;
    assert(NiObject::LookupClone(original.m_pObject, context, mapped) && mapped == cloned);
    source.CopyMemberData(&second, context);
    assert(second.m_spInterpolator.m_pObject == cloned && cloned->GetRefCount() == 2);
    source.CopyMemberData(&first, context);
    assert(first.m_spInterpolator.m_pObject == cloned && cloned->GetRefCount() == 2);
    second.SetInterpolator(nullptr, 0);
    assert(cloned->GetRefCount() == 1 && original->GetRefCount() == 2);
}

void CheckLegacyChildren()
{
    LegacyLookSlots slots{};
    auto& child = slots.m_aspInterpolators;
    NiPointer<NiInterpolator> position(new NiPoint3Interpolator);
    NiPointer<NiInterpolator> scalar(new NiFloatInterpolator(nullptr));
    slots.SetTranslateInterpolator(position.m_pObject);
    slots.SetRollInterpolator(scalar.m_pObject);
    assert(child[0] == position.m_pObject && child[1] == scalar.m_pObject && !child[2]);
    slots.SetScaleInterpolator(scalar.m_pObject);
    slots.SetRollInterpolator(scalar.m_pObject);
    assert(child[2] == scalar.m_pObject && scalar->GetRefCount() == 3 && position->GetRefCount() == 2);
    slots.SetRollInterpolator(position.m_pObject);
    assert(position->GetRefCount() == 3 && scalar->GetRefCount() == 2);
    slots.SetScaleInterpolator(nullptr);
    slots.SetRollInterpolator(nullptr);
    assert(position->GetRefCount() == 2 && scalar->GetRefCount() == 1);
    position = static_cast<NiInterpolator*>(nullptr);
    // The slot now owns the only reference: reassigning itself may not delete it.
    slots.SetTranslateInterpolator(child[0]);
    assert(child[0]->GetRefCount() == 1);
    slots.SetTranslateInterpolator(nullptr);
    assert(!child[0] && !child[1] && !child[2]);
}

void CheckLegacyTransfer()
{
    using K = NiAnimationKey;
    const auto saved = FnvKeys::registry;
    constexpr auto pos = K::POSKEY * FnvKeys::Modes + K::LINKEY;
    FnvKeys::registry.sizes[pos] = sizeof(LinearPositionKey);
    FnvKeys::Set(pos, FnvKeys::Delete, NiStepPosKey_DeleteArray);
    FnvKeys::RegisterTrack(K::TCBKEY);
    auto allocate = FnvKeys::FloatOp<void* (*)(unsigned)>(FnvKeys::Allocate, K::TCBKEY);
    auto* points = static_cast<PositionKeyInterpolator*>(NiTrackSampling::AllocateBasicPosition(3));
    auto* scales = static_cast<TimedAnimationKey*>(allocate(2));
    auto* pBlock = reinterpret_cast<unsigned char*>(points) - sizeof(unsigned);
    auto* sBlock = reinterpret_cast<unsigned char*>(scales) - sizeof(unsigned);
    points[2].m_fTime = 8.f;
    static_cast<FnvKeys::TCB*>(static_cast<void*>(scales))[1].value = 6.f;
    {
        NiTransformData old{};
        old.SetPositionKeyStorage(points, 3, K::LINKEY);
        old.SetScaleKeyStorage(scales, 2, K::TCBKEY);
        NiPoint3Interpolator translate;
        NiFloatInterpolator scale(nullptr);
        translate.m_uiLastKeyIndex = 13;
        scale.m_uiLastIdx = 17;
        translate.SetKeys(nullptr, 0, K::NOINTERP);
        scale.SetKeys(nullptr, 0, K::NOINTERP);
        assert(!translate.m_spPosData.m_pObject && !scale.m_spFloatData.m_pObject);
        assert(translate.m_uiLastKeyIndex == 13 && scale.m_uiLastIdx == 17);

        // A42570 transfers to the child before detaching from the transform.
        translate.SetKeys(old.m_pkPositionKeys, old.m_usNumPosKeys, old.m_ePosType);
        old.SetPositionKeyStorage(nullptr, 0, K::NOINTERP);
        scale.SetKeys(old.m_pkScaleKeyArray, old.m_usNumScaleKeys, old.m_eScaleType);
        old.SetScaleKeyStorage(nullptr, 0, K::NOINTERP);
        auto* p = translate.m_spPosData.m_pObject;
        auto* s = scale.m_spFloatData.m_pObject;
        assert(p && s && p->GetRefCount() == 1 && s->GetRefCount() == 1);
        assert(p->m_pkKeys == points && p->m_uiNumKeys == 3 && p->m_eType == K::LINKEY && p->m_ucKeySize == 16);
        assert(s->m_pkKeys == scales && s->m_uiNumKeys == 2 && s->m_eType == K::TCBKEY && s->m_ucKeySize == 28);
        assert(!translate.m_uiLastKeyIndex && !scale.m_uiLastIdx);

        translate.m_uiLastKeyIndex = 2;
        scale.m_uiLastIdx = 1;
        translate.SetKeys(points, 0, K::LINKEY);
        scale.SetKeys(scales, 0, K::TCBKEY);
        assert(translate.m_spPosData.m_pObject == p && scale.m_spFloatData.m_pObject == s);
        assert(translate.m_uiLastKeyIndex == 2 && scale.m_uiLastIdx == 1);
        assert(!p->m_pkKeys && !p->m_uiNumKeys && !p->m_ucKeySize && p->m_eType == K::NOINTERP);
        assert(!s->m_pkKeys && !s->m_uiNumKeys && !s->m_ucKeySize && s->m_eType == K::NOINTERP);
        assert(FnvMemory::Size(pBlock) && FnvMemory::Size(sBlock));
        assert(points[2].m_fTime == 8.f && static_cast<FnvKeys::TCB*>(static_cast<void*>(scales))[1].value == 6.f);

        s->SetKeys(scales, 2, K::NOINTERP);
        assert(!s->m_pkKeys && !s->m_uiNumKeys && !s->m_ucKeySize && s->m_eType == K::NOINTERP);
        translate.SetKeys(points, 3, K::LINKEY);
        scale.SetKeys(scales, 2, K::TCBKEY);
        assert(!translate.m_uiLastKeyIndex && !scale.m_uiLastIdx);
        assert(p->m_pkKeys == points && s->m_pkKeys == scales);
    }
    assert(!FnvMemory::Size(pBlock) && !FnvMemory::Size(sBlock));
    FnvKeys::registry = saved;
}

void CheckLegacyTracks()
{
    CheckLegacySettings();
    CheckLegacyChildren();
    CheckSingleControllerCopy();
    CheckLegacyTransfer();
    std::puts("Win32 legacy conversion: 32 flag patterns, aliasing, look-at child ownership and key transfers passed");
}
}
