void checkBlendGrowth()
{
    auto& growth = NiBlendInterpolator::ms_ucArrayGrowBy;
    assert(growth == 2);
    NiPointer<NiInterpolator> owner(new NiInterpolator);
    {
        NiBlendInterpolator blend(false, 0.125f, 0);
        growth = 0;
        assert(!blend.GrowInterpolatorArray() && !blend.m_pkInterpArray && !blend.m_ucArraySize);
        growth = 2;
        assert(blend.GrowInterpolatorArray() && blend.m_ucArraySize == 4);
        auto* slots = blend.m_pkInterpArray;
        for (int i = 0; i < 4; ++i) {
            auto& item = slots[i];
            assert(!item.m_spControllerInterpolator);
            item.m_fWeight = i + 0.125f;
            item.m_fNormalizedWeight = i + 0.25f;
            item.m_cPriority = static_cast<char>(i - 2);
            item.m_fEaseSpinner = i + 0.75f;
            item.m_fLastEvaluationTime = i - 9.5f;
        }
        slots[3].m_spControllerInterpolator = owner.m_pObject;
        blend.m_ucInterpCount = 1;
        blend.m_ucSingleIdx = 3;
        blend.m_pkSingleInterpolator = owner.m_pObject;
        growth = 0;
        assert(!blend.GrowInterpolatorArray() && blend.m_pkInterpArray == slots);
        assert(blend.m_ucArraySize == 4 && owner->GetRefCount() == 2);
        growth = 2;
        assert(blend.GrowInterpolatorArray() && blend.m_ucArraySize == 6);
        assert(blend.m_ucInterpCount == 1 && blend.m_ucSingleIdx == 3);
        assert(blend.m_pkSingleInterpolator == owner.m_pObject && owner->GetRefCount() == 2);
        for (int i = 0; i < 6; ++i) {
            const auto& item = blend.m_pkInterpArray[i];
            assert(item.m_spControllerInterpolator.m_pObject == (i == 3 ? owner.m_pObject : nullptr));
            if (i < 4) {
                assert(item.m_fWeight == i + 0.125f && item.m_fNormalizedWeight == i + 0.25f);
                assert(item.m_cPriority == i - 2 && item.m_fEaseSpinner == i + 0.75f);
                assert(item.m_fLastEvaluationTime == i - 9.5f);
            }
        }
    }
    assert(owner->GetRefCount() == 1);
}

struct ComparedInterpolator final : NiInterpolator
{
    mutable unsigned calls = 0;
    mutable NiObject* argument = nullptr;
    bool IsEqual(NiObject* object) const override
    {
        ++calls;
        argument = object;
        return NiObject::IsEqual(object);
    }
};

void checkBlendEquality()
{
    NiBlendInterpolator left(false, 0.25f, 3), right(false, 0.25f, 3), smaller(false, 0.25f, 2);
    // Retail constructors initialize item pointers, not the scalar fields
    // that equality reads even in unused slots.
    for (auto* blend : {&left, &right, &smaller})
        for (unsigned i = 0; i < blend->m_ucArraySize; ++i)
            blend->m_pkInterpArray[i] = Item{};
    NiObject& lhs = left;
    assert(lhs.GetRTTI() == &NiBlendInterpolator::ms_RTTI);
    assert(lhs.GetRTTI()->m_pkBaseRTTI == &NiInterpolator::ms_RTTI);
    assert(!std::strcmp(lhs.GetRTTI()->m_pcName, "NiBlendInterpolator"));
    assert(!lhs.IsEqual(nullptr) && !lhs.IsEqual(&smaller));

    // All slots count, even the final empty slot. Runtime caches do not.
    auto& empty = right.m_pkInterpArray[2];
    empty.m_fLastEvaluationTime = 17.f;
    right.m_fLastTime = 3.5f;
    right.m_fHighSumOfWeights = 1.f;
    right.m_fNextHighSumOfWeights = -2.f;
    right.m_fHighEaseSpinner = 0.5f;
    assert(lhs.IsEqual(&right) && right.IsEqual(&left));
    auto differs = [&](auto& field, auto changed) {
        const auto original = field;
        field = changed;
        assert(!lhs.IsEqual(&right) && !right.IsEqual(&left));
        field = original;
        assert(lhs.IsEqual(&right));
    };
    differs(empty.m_fWeight, 0.5f);
    differs(empty.m_fNormalizedWeight, 1.f);
    differs(empty.m_cPriority, -7);
    differs(empty.m_fEaseSpinner, 0.25f);
    differs(right.m_uFlags, 0x80);
    differs(right.m_fWeightThreshold, 0.5f);
    differs(right.m_ucInterpCount, 1);
    differs(right.m_ucSingleIdx, 2);
    differs(right.m_fSingleTime, 5.f);
    differs(right.m_cHighPriority, -127);
    differs(right.m_cNextHighPriority, 7);

    auto* first = new ComparedInterpolator;
    auto& a = left.m_pkInterpArray[1];
    auto& b = right.m_pkInterpArray[1];
    a.m_spControllerInterpolator = first;
    assert(!a.IsEqual(b) && !b.IsEqual(a) && !first->calls);
    b.m_spControllerInterpolator = new NiFloatInterpolator;
    assert(!a.IsEqual(b) && first->argument == b.m_spControllerInterpolator.m_pObject);
    auto* second = new NiInterpolator;
    b.m_spControllerInterpolator = second;
    assert(a.IsEqual(b) && first->argument == second);
    left.m_ucInterpCount = right.m_ucInterpCount = 1;
    left.m_ucSingleIdx = right.m_ucSingleIdx = 1;
    assert(lhs.IsEqual(&right)); // item equality does not require identity

    // Slot comparison and the borrowed pointer each dispatch on the left.
    left.m_pkSingleInterpolator = first;
    first->calls = 0;
    assert(!lhs.IsEqual(&right) && first->calls == 2 && first->argument == nullptr);
    assert(!right.IsEqual(&left));
    right.m_pkSingleInterpolator = second;
    first->calls = 0;
    assert(!lhs.IsEqual(&right) && first->calls == 2 && first->argument == second);
    right.m_pkSingleInterpolator = first;
    first->calls = 0;
    assert(lhs.IsEqual(&right) && first->calls == 2 && first->argument == first);
    assert(first->GetRefCount() == 1 && second->GetRefCount() == 1);
}

void checkValueBlendEquality()
{
    NiBlendPoint3Interpolator point(false, 0.f, 0), otherPoint(false, 0.f, 0);
    NiBlendColorInterpolator color(false, 0.f, 0), otherColor(false, 0.f, 0);
    NiObject& xyz = point;
    NiObject& rgba = color;
    assert(xyz.GetRTTI() == &NiBlendPoint3Interpolator::ms_RTTI);
    assert(rgba.GetRTTI() == &NiBlendColorInterpolator::ms_RTTI);
    assert(xyz.GetRTTI()->m_pkBaseRTTI == &NiBlendInterpolator::ms_RTTI);
    assert(rgba.GetRTTI()->m_pkBaseRTTI == &NiBlendInterpolator::ms_RTTI);
    assert(!std::strcmp(xyz.GetRTTI()->m_pcName, "NiBlendPoint3Interpolator"));
    assert(!std::strcmp(rgba.GetRTTI()->m_pcName, "NiBlendColorInterpolator"));
    assert(!xyz.IsEqual(&rgba) && !rgba.IsEqual(&xyz));
    otherPoint.m_bValidValue = otherColor.m_bValidValue = true;
    assert(xyz.IsEqual(&otherPoint) && rgba.IsEqual(&otherColor));
    for (auto field : {&NiPoint3::x, &NiPoint3::y, &NiPoint3::z}) {
        otherPoint.m_kPoint3Value.*field = 0.5f;
        assert(!xyz.IsEqual(&otherPoint));
        point.m_kPoint3Value.*field = 0.5f;
        assert(xyz.IsEqual(&otherPoint));
    }
    for (auto field : {&NiColorA::r, &NiColorA::g, &NiColorA::b, &NiColorA::a}) {
        otherColor.m_kColorValue.*field = 0.25f;
        assert(!rgba.IsEqual(&otherColor));
        color.m_kColorValue.*field = 0.25f;
        assert(rgba.IsEqual(&otherColor));
    }
    otherPoint.m_fWeightThreshold = otherColor.m_fWeightThreshold = 1.f;
    assert(!xyz.IsEqual(&otherPoint) && !rgba.IsEqual(&otherColor));
}
