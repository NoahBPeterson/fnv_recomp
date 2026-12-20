void checkBlendViewer()
{
    static_assert(offsetof(NiControllerManager, m_kSequenceArray) == 0x34);
    static_assert(offsetof(NiControllerSequence, m_kName) == 8 &&
                  offsetof(NiControllerSequence, m_uiNumControlledBlocks) == 0xc &&
                  offsetof(NiControllerSequence, m_pInterpArray) == 0x14 &&
                  offsetof(NiControllerSequence, m_eAnimationState) == 0x44);
    assert(!NiBlendViewer::current && !NiBlendViewer::previous);

    BaseBlend blend(true, 0.125f, 5);
    blend.m_ucInterpCount = 3;
    blend.m_cHighPriority = -7;
    blend.m_cNextHighPriority = -128;
    blend.m_fHighSumOfWeights = 1.25f;
    blend.m_fNextHighSumOfWeights = -2.5f;
    NiPointer<NiInterpolator> child(new NiFloatInterpolator(-7.75f)), missing(new NiInterpolator);
    auto* items = blend.m_pkInterpArray;
    for (unsigned i = 0; i < 5; ++i)
        items[i] = Item{};
    items[2].m_spControllerInterpolator = missing;
    for (unsigned i : {1u, 4u}) {
        items[i].m_spControllerInterpolator = child;
        items[i].m_cPriority = i == 1 ? -7 : -128;
        items[i].m_fWeight = i == 1 ? 0.75f : 0.25f;
        items[i].m_fNormalizedWeight = i == 1 ? 1.f : 0.f;
        items[i].m_fEaseSpinner = 0.5f;
    }

    // These classes have no isolated constructors yet. Only their PC data
    // offsets are read. Keep a guard reference across all NiPointer releases.
    alignas(NiControllerSequence) unsigned char rows[3][sizeof(NiControllerSequence)]{};
    alignas(NiControllerManager) unsigned char managers[2][sizeof(NiControllerManager)]{};
    NiControllerSequence__InterpArrayItem blocks[3]{};
    blocks[1].m_spControllerInterpolator = child;
    blocks[2].m_spControllerInterpolator = missing; // beyond m_uiNumControlledBlocks
    auto sequence = [&](int row, NiControllerSequence::AnimState state, char* name) {
        auto* seq = reinterpret_cast<NiControllerSequence*>(rows[row]);
        seq->m_uiRefCount = 1;
        seq->m_kName.m_kHandle = name;
        seq->m_eAnimationState = state;
        seq->m_uiNumControlledBlocks = 2;
        seq->m_uiNumIDTags = 3;
        seq->m_pInterpArray = blocks;
        return seq;
    };
    NiFixedString firstName("Primary"), secondName("Fallback");
    auto* inactive = sequence(0, NiControllerSequence::INACTIVE, nullptr);
    auto* first = sequence(1, NiControllerSequence::MORPHSOURCE, firstName.m_kHandle);
    auto* second = sequence(2, NiControllerSequence::ANIMATING, secondName.m_kHandle);
    NiPointer<NiControllerSequence> slots[] = {inactive, nullptr, first, second};
    auto* primary = reinterpret_cast<NiControllerManager*>(managers[0]);
    auto* fallback = reinterpret_cast<NiControllerManager*>(managers[1]);
    primary->m_uiRefCount = fallback->m_uiRefCount = 1;
    auto& array = primary->m_kSequenceArray;
    array.m_pBase = slots;
    array.m_usMaxSize = 4;
    array.m_usSize = 3;
    array.m_usESize = 2;
    auto& older = fallback->m_kSequenceArray;
    older.m_pBase = slots + 3;
    older.m_usMaxSize = older.m_usSize = older.m_usESize = 1;
    assert(!primary->FindSequenceForInterpolator(nullptr, false));
    assert(!primary->FindSequenceForInterpolator(missing, true));
    assert(primary->FindSequenceForInterpolator(child, false) == inactive);
    assert(primary->FindSequenceForInterpolator(child, true) == first);
    array.m_usSize = 4;
    assert(primary->FindSequenceForInterpolator(child, true) == first);
    array.m_usSize = 3;

    auto inspect = [&](const char* sequenceLine) {
        NiViewerStringsArray lines(0, 2);
        static_cast<NiObject&>(blend).GetViewerStrings(&lines);
        unsigned index = 0;
        auto line = [&](const char* text) {
            assert(index < lines.m_usSize && !std::strcmp(lines.m_pBase[index], text));
            _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[index++]));
        };
        auto object = [&](NiObject* value, const char* refs) {
            char address[48];
            sprintf_s(address, "this = %p", static_cast<void*>(value));
            line("--- NiObject ---");
            line(address);
            line(refs);
            line("--- NiInterpolator ---");
        };
        object(&blend, "m_uiRefCount = 0");
        line("--- NiBlendInterpolator ---");
        line("m_ucArraySize = 5");
        line("ms_ucArrayGrowBy = 2");
        line(blend.m_uFlags == 1 ? "ManagerControlled = true" : "ManagerControlled = false");
        line("m_fWeightThreshold = 0.125");
        line("m_cHighPriority = -7");
        line("m_cNextHighPriority = -128");
        line("m_fHighSumOfWeights = 1.25");
        line("m_fNextHighSumOfWeights = -2.5");
        line(blend.m_uFlags == 1 ? "m_bOnlyUseHighestWeight = false" : "m_bOnlyUseHighestWeight = true");
        line("m_ucInterpCount = 3");
        line("m_ucSingleIdx = 255");
        if (sequenceLine) {
            for (bool last : {false, true}) {
                line(sequenceLine);
                line(last ? "m_cPriority = 128" : "m_cPriority = 249");
                line(last ? "m_fWeight = 0.25" : "m_fWeight = 0.75");
                line(last ? "m_fNormalizedWeight = 0" : "m_fNormalizedWeight = 1");
                line("m_fEaseSpinner = 0.5");
                object(child.m_pObject, "m_uiRefCount = 4");
                line("--- NiKeyBasedInterpolator ---");
                line("--- NiFloatInterpolator ---");
                line("m_fFloatValue = -7.75");
                line("m_spFloatData = 00000000");
            }
        }
        assert(index == lines.m_usSize && index == lines.m_usESize);
        assert(child->GetRefCount() == 4 && missing->GetRefCount() == 3);
        assert(primary->GetRefCount() == 1 && fallback->GetRefCount() == 1);
        assert(inactive->GetRefCount() == 2 && first->GetRefCount() == 2 && second->GetRefCount() == 2);
    };
    inspect(nullptr);
    NiBlendViewer::Push(fallback);
    NiBlendViewer::Push(nullptr);
    assert(!NiBlendViewer::current && NiBlendViewer::previous == fallback);
    inspect(nullptr);
    NiBlendViewer::Push(fallback);
    NiBlendViewer::Push(primary);
    assert(NiBlendViewer::current == primary && NiBlendViewer::previous == fallback);
    inspect("NiControllerSequence = Primary");
    first->m_eAnimationState = NiControllerSequence::INACTIVE;
    assert(!primary->FindSequenceForInterpolator(child, true));
    blend.m_uFlags = 2;
    inspect("NiControllerSequence = Fallback");
    second->m_eAnimationState = NiControllerSequence::INACTIVE;
    inspect(nullptr);
    NiBlendViewer::Clear();
    assert(!NiBlendViewer::current && !NiBlendViewer::previous);
}
