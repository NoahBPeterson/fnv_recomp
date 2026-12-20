void checkBlendLifetime()
{
    const float invalid = NiBlendInterpolator::INVALID_TIME;
    assert(invalid == -FLT_MAX);
    NiBlendInterpolator empty(false, 0.f, 0);
    assert(!empty.m_uFlags && !empty.m_pkInterpArray && !empty.m_ucArraySize);
    assert(empty.FindHighestWeightIndex() == 0xff);
    NiPointer<NiInterpolator> child(new NiInterpolator);
    {
        NiBlendInterpolator blend(true, 0.25f, 4);
        assert(blend.m_uFlags == 1 && blend.m_fWeightThreshold == 0.25f);
        assert(blend.m_ucArraySize == 4 && !blend.m_ucInterpCount && blend.m_ucSingleIdx == 0xff);
        assert(blend.m_cHighPriority == -128 && blend.m_cNextHighPriority == -128);
        assert(!blend.m_pkSingleInterpolator && blend.m_fLastTime == invalid);
        assert(blend.m_fSingleTime == invalid && blend.m_fHighSumOfWeights == invalid);
        assert(blend.m_fNextHighSumOfWeights == invalid && blend.m_fHighEaseSpinner == invalid);
        auto* items = blend.m_pkInterpArray;
        for (unsigned i = 0; i < 4; ++i) {
            assert(!items[i].m_spControllerInterpolator);
            items[i] = Item{};
            items[i].m_fLastEvaluationTime = i + 0.5f;
        }
        items[0].m_fNormalizedWeight = -1.f;
        assert(blend.FindHighestWeightIndex() == 0xff);
        // The ordinary scan uses all capacity, including empty slots.
        items[1].m_fNormalizedWeight = items[3].m_fNormalizedWeight = 0.75f;
        assert(blend.FindHighestWeightIndex() == 1);
        blend.m_ucInterpCount = 1;
        blend.m_ucSingleIdx = 3;
        items[3].m_spControllerInterpolator = child.m_pObject;
        blend.m_pkSingleInterpolator = child.m_pObject;
        blend.m_fSingleTime = -8.f;
        assert(blend.FindHighestWeightIndex() == 3);
        assert(blend.GetLastEvaluationTime(3) == -8.f && blend.GetLastEvaluationTime(1) == 1.5f);
        blend.NormalizeWeights(); // not dirty
        assert(items[3].m_fNormalizedWeight == 0.75f);
        blend.m_uFlags |= 4;
        blend.NormalizeWeights();
        assert(blend.m_uFlags == 1 && items[3].m_fNormalizedWeight == 1.f);
        assert(items[1].m_fNormalizedWeight == 0.75f && blend.m_fHighSumOfWeights == invalid);
        items[0].m_spControllerInterpolator = child.m_pObject;
        blend.m_ucInterpCount = 2;
        assert(blend.GetLastEvaluationTime(3) == 3.5f && child->GetRefCount() == 3);
    }
    assert(child->GetRefCount() == 1); // the single shortcut was borrowed
}

void checkPairWeights()
{
    NiBlendInterpolator blend(true, 0.f, 4);
    auto* items = blend.m_pkInterpArray;
    for (unsigned i = 0; i < 4; ++i)
        items[i] = Item{};
    auto& first = items[1];
    auto& second = items[3];
    first.m_spControllerInterpolator = new NiInterpolator;
    second.m_spControllerInterpolator = new NiInterpolator;
    blend.m_ucInterpCount = 2;
    items[2].m_fNormalizedWeight = 0.125f;
    auto run = [&](float a, float b, float threshold, bool winner, float x, float y) {
        blend.m_uFlags = winner ? 7 : 5;
        blend.m_fWeightThreshold = threshold;
        first.m_fWeight = a;
        second.m_fWeight = b;
        blend.NormalizeWeights();
        assert(blend.m_uFlags == (winner ? 3 : 1));
        assert(std::fabs(first.m_fNormalizedWeight - x) < 1.e-6f);
        assert(std::fabs(second.m_fNormalizedWeight - y) < 1.e-6f);
        assert(items[2].m_fNormalizedWeight == 0.125f);
    };
    first.m_fEaseSpinner = second.m_fEaseSpinner = 1.f;
    run(0.f, 0.f, 0.f, true, 0.f, 0.f);
    run(1.f, 1.f, 0.5f, false, 0.5f, 0.5f);
    run(1.f, 1.f, 0.f, true, 1.f, 0.f);
    run(1.f, 3.f, 0.f, true, 0.f, 1.f);
    // PC A36BD0 sets the second result to one if either weight was removed.
    run(0.8f, 0.2f, 0.3f, false, 0.8f, 1.f);
    run(0.2f, 0.8f, 0.3f, false, 0.f, 1.f);
    first.m_cPriority = 1;
    run(1.f, 3.f, 0.f, false, 1.f, 0.f);
    first.m_fEaseSpinner = 0.5f;
    run(1.f, 1.f, 0.f, false, 1.f / 3.f, 2.f / 3.f);
    first.m_fEaseSpinner = 1.f;
    second.m_cPriority = 2;
    second.m_fEaseSpinner = 0.5f;
    run(1.f, 1.f, 0.f, false, 2.f / 3.f, 1.f / 3.f);
}

void checkManyWeights()
{
    NiBlendInterpolator blend(false, 0.f, 5);
    auto* items = blend.m_pkInterpArray;
    auto active = [&](unsigned i, float weight, char priority, float ease) {
        items[i] = Item{};
        items[i].m_spControllerInterpolator = new NiInterpolator;
        items[i].m_fWeight = weight;
        items[i].m_cPriority = priority;
        items[i].m_fEaseSpinner = ease;
    };
    active(0, 4.f, 7, 0.5f);
    active(1, 4.f, 7, 0.25f);
    items[2] = Item{};
    items[2].m_fNormalizedWeight = 0.125f;
    active(3, 1.f, 4, 1.f);
    active(4, 8.f, -1, 1.f);
    blend.m_ucInterpCount = 4;
    blend.m_cHighPriority = 7;
    blend.m_cNextHighPriority = 4;
    auto check = [&](std::initializer_list<float> weights) {
        blend.m_uFlags |= 4;
        blend.NormalizeWeights();
        assert(!(blend.m_uFlags & 4) && weights.size() == blend.m_ucArraySize);
        unsigned i = 0;
        for (float expected : weights)
            assert(std::fabs(items[i++].m_fNormalizedWeight - expected) < 1.e-6f);
    };
    check({0.5f, 0.25f, 0.125f, 0.25f, 0.f});
    assert(blend.m_fHighSumOfWeights == 3.f && blend.m_fNextHighSumOfWeights == 1.f);
    assert(blend.m_fHighEaseSpinner == 0.5f);
    // Only occupied slots contribute to the retained sum, but the PC scales
    // every nonzero result in the second pass, including the empty slot.
    blend.m_fWeightThreshold = 0.3f;
    check({1.f, 0.f, 0.25f, 0.f, 0.f});
    blend.m_fWeightThreshold = 1.1f;
    check({0.f, 0.f, 0.f, 0.f, 0.f});
    assert(blend.FindHighestWeightIndex() == 0xff);

    blend.m_fWeightThreshold = 0.f;
    items[0].m_fWeight = 2.f;
    check({0.25f, 0.25f, 0.f, 0.25f, 0.f}); // still using cached sums
    assert(blend.m_fHighSumOfWeights == 3.f);
    blend.m_fHighSumOfWeights = NiBlendInterpolator::INVALID_TIME;
    check({1.f / 3.f, 1.f / 3.f, 0.f, 1.f / 3.f, 0.f});
    assert(blend.m_fHighSumOfWeights == 2.f);
    blend.m_uFlags |= 2;
    check({1.f, 0.f, 0.f, 0.f, 0.f}); // earliest of three equal weights
    items[2].m_fNormalizedWeight = 0.75f;
    check({0.f, 0.f, 1.f, 0.f, 0.f}); // winner scan also includes empty slots
    assert(blend.FindHighestWeightIndex() == 2);
}

void checkBlendWeights()
{
    const auto count = NiRefObject::ms_lObjectCount;
    checkBlendLifetime();
    checkPairWeights();
    checkManyWeights();
    assert(NiRefObject::ms_lObjectCount == count);
}
