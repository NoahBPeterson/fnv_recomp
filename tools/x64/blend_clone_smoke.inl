// Observe the two virtual phases while keeping NiFloatInterpolator's real
// clone, shared key data and NiObject's processed-map implementation.
struct BlendCloneChild final : NiFloatInterpolator
{
    NiBlendInterpolator* source;
    unsigned copied = 0, processed = 0;

    BlendCloneChild(NiBlendInterpolator* parent, NiFloatData* data)
        : NiFloatInterpolator(data), source(parent) {}

    NiObject* MakeClone(CloningProcess& process) override
    {
        NiObject* parent = nullptr;
        assert(source->FindClone(process, parent) && parent != nullptr);
        assert(!NiObject::HasProcessedClone(source, process));
        ++copied;
        return NiFloatInterpolator::MakeClone(process);
    }

    void ProcessClone(CloningProcess& process) override
    {
        assert(NiObject::HasProcessedClone(source, process));
        NiObject* parent = nullptr;
        assert(source->FindClone(process, parent));
        assert(!static_cast<NiBlendInterpolator*>(parent)->m_pkSingleInterpolator);
        ++processed;
        NiFloatInterpolator::ProcessClone(process);
    }
};

void checkEmptyBlendClone()
{
    NiPointer<NiInterpolator> external(new NiInterpolator);
    NiBlendInterpolator source(false, 0.25f, 0);
    for (unsigned mode : {0u, 1u, 2u}) {
        TestContext context;
        NiBlendInterpolator dest(false, 0.f, 0);
        source.m_pkSingleInterpolator = mode ? external.m_pObject : nullptr;
        if (mode == 2)
            external->CopyMemberData(nullptr, context); // a null map value is still a hit
        source.CopyMembers(&dest, context);
        NiObject* mapped = nullptr;
        assert(source.FindClone(context, mapped) && mapped == &dest);
        assert(!dest.m_ucArraySize && dest.m_fWeightThreshold == 0.25f);
        assert(!dest.m_pkSingleInterpolator && !NiObject::HasProcessedClone(&source, context));
        source.ProcessClone(context);
        assert(NiObject::HasProcessedClone(&source, context));
        assert(dest.m_pkSingleInterpolator == (mode == 1 ? external.m_pObject : nullptr));
        assert(!NiObject::HasProcessedClone(external.m_pObject, context));
        assert(external->GetRefCount() == 1);
    }
}

void checkPopulatedBlendClone(bool managed, bool repeated)
{
    constexpr unsigned last = 254;
    NiPointer<NiFloatData> data(new NiFloatData);
    NiBlendInterpolator source(managed, 0.375f, last + 1);
    auto* child = new BlendCloneChild(&source, data.m_pObject);
    child->m_fFloatValue = -6.125f;
    source.m_uFlags |= 0x82;
    source.m_ucInterpCount = repeated ? 2 : 1;
    source.m_ucSingleIdx = repeated ? 0xff : last;
    source.m_pkSingleInterpolator = repeated ? nullptr : child;
    source.m_fSingleTime = 11.25f;
    source.m_cHighPriority = 9;
    source.m_cNextHighPriority = -12;
    source.m_fHighSumOfWeights = 1.5f;
    source.m_fNextHighSumOfWeights = 0.75f;
    source.m_fHighEaseSpinner = 0.5f;
    source.m_fLastTime = 18.f;
    for (unsigned i = 0; i <= last; ++i) {
        auto& slot = source.m_pkInterpArray[i];
        if (i == last || (repeated && i == 1))
            slot.m_spControllerInterpolator = child;
        slot.m_fWeight = i + 0.125f;
        slot.m_fNormalizedWeight = i + 0.25f;
        slot.m_cPriority = static_cast<char>(int(i) - 127);
        slot.m_fEaseSpinner = i + 0.75f;
        slot.m_fLastEvaluationTime = i - 10.5f;
    }
    const unsigned slots = repeated ? 2u : 1u;
    const unsigned copies = managed ? 0u : slots;
    assert(child->GetRefCount() == slots && data->GetRefCount() == 2);
    {
        TestContext context;
        NiBlendInterpolator dest(false, 0.f, 0);
        source.CopyMembers(&dest, context);
        NiObject* mapped = nullptr;
        assert(source.FindClone(context, mapped) && mapped == &dest);
        assert(child->copied == copies && child->processed == 0);
        assert(child->GetRefCount() == slots && data->GetRefCount() == 2 + copies);
        assert(dest.m_uFlags == source.m_uFlags && dest.m_ucArraySize == 255);
        assert(dest.m_fWeightThreshold == source.m_fWeightThreshold);
        assert(dest.m_pkInterpArray && dest.m_pkInterpArray != source.m_pkInterpArray);
        assert(dest.m_ucInterpCount == copies && !dest.m_pkSingleInterpolator);
        assert(dest.m_ucSingleIdx == (managed ? 0xff : source.m_ucSingleIdx));
        assert(dest.m_cHighPriority == (managed ? -128 : 9));
        assert(dest.m_cNextHighPriority == (managed ? -128 : -12));
        assert(dest.m_fSingleTime == (managed ? -FLT_MAX : source.m_fSingleTime));
        assert(dest.m_fHighSumOfWeights == -FLT_MAX && dest.m_fNextHighSumOfWeights == -FLT_MAX);
        assert(dest.m_fHighEaseSpinner == -FLT_MAX && dest.m_fLastTime == -FLT_MAX);
        for (unsigned i = 0; i <= last; ++i) {
            const auto& from = source.m_pkInterpArray[i];
            const auto& to = dest.m_pkInterpArray[i];
            auto* copy = static_cast<NiFloatInterpolator*>(to.m_spControllerInterpolator.m_pObject);
            if (managed || !from.m_spControllerInterpolator) {
                assert(!copy);
            } else {
                assert(copy && copy != child && copy->GetRefCount() == 1);
                assert(copy->m_spFloatData.m_pObject == data.m_pObject);
                assert(copy->m_fFloatValue == child->m_fFloatValue);
            }
            // The managed branch initializes only the item pointer at A370A0.
            if (!managed) {
                assert(to.m_fWeight == from.m_fWeight && to.m_fNormalizedWeight == from.m_fNormalizedWeight);
                assert(to.m_cPriority == from.m_cPriority && to.m_fEaseSpinner == from.m_fEaseSpinner);
                assert(to.m_fLastEvaluationTime == from.m_fLastEvaluationTime);
            }
        }
        auto* lastCopy = dest.m_pkInterpArray[last].m_spControllerInterpolator.m_pObject;
        assert(child->FindClone(context, mapped) == !managed);
        if (!managed)
            assert(mapped == lastCopy);
        if (repeated)
            assert(dest.m_pkInterpArray[1].m_spControllerInterpolator.m_pObject != lastCopy);
        NiObject& object = source;
        object.ProcessClone(context);
        assert(child->processed == slots && NiObject::HasProcessedClone(child, context));
        assert(!NiObject::HasProcessedClone(&dest, context));
        auto* expected = managed ? source.m_pkSingleInterpolator : repeated ? nullptr : lastCopy;
        assert(dest.m_pkSingleInterpolator == expected);
        assert(!lastCopy || lastCopy->GetRefCount() == 1);
    }
    assert(child->GetRefCount() == slots && data->GetRefCount() == 2);
}

void checkBlendCloning()
{
    const auto count = NiRefObject::ms_lObjectCount;
    checkEmptyBlendClone();
    checkPopulatedBlendClone(false, false);
    checkPopulatedBlendClone(false, true);
    checkPopulatedBlendClone(true, false);
    assert(NiRefObject::ms_lObjectCount == count);
}
