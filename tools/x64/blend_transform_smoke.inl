// Supply child samples and observe dispatch. All weighting, normalization,
// registration, controller routing and target writes use production code.
struct TransformSample final : NiInterpolator
{
    NiQuatTransform pose;
    unsigned calls = 0;
    float sampled = 0.f;
    NiObjectNET* received = nullptr;
    bool success = true;
    NiAVObject** slot = nullptr;
    NiAVObject* replacement = nullptr;

    bool UpdateTransform(float time, NiObjectNET* target, NiQuatTransform& value) override
    {
        ++calls;
        sampled = time;
        received = target;
        value = pose;
        if (slot)
            *slot = replacement;
        return success;
    }
};

struct TransformBlendInput final : NiBinaryStream
{
    unsigned char bytes[128];
    unsigned size = 0;

    template<class T> void put(T value)
    {
        assert(size + sizeof(value) <= sizeof(bytes));
        std::memcpy(bytes + size, &value, sizeof(value));
        size += sizeof(value);
    }
    TransformBlendInput()
    {
        m_pfnRead = [](NiBinaryStream* io, void* dst, unsigned n, unsigned* width, unsigned count) {
            auto& input = *static_cast<TransformBlendInput*>(io);
            assert(count == 1 && *width == n && input.GetPosition() + n <= input.size);
            std::memcpy(dst, input.bytes + input.GetPosition(), n);
            return n;
        };
    }
};

void checkTransformBlendLoad()
{
    // The old transform disappears at the same boundary as the wide indexes.
    for (unsigned version : {0x0a01006du, 0x0a01006eu})
    {
        NiStream stream;
        stream.m_uiNifFileVersion = version;
        TransformBlendInput input;
        const bool wide = version < 0x0a01006e;
        auto index = [&](unsigned value) {
            if (wide)
                input.put<unsigned short>(static_cast<unsigned short>(value));
            else
                input.put<unsigned char>(static_cast<unsigned char>(value));
        };
        input.put(0u); // NiObject group ID
        index(0);
        if (wide)
            input.put<unsigned short>(4);
        input.put<unsigned char>(0);
        input.put(0.75f);
        input.put<unsigned char>(1);
        index(0);
        index(0xffff);
        input.put(0xffffffffu);
        input.put(8.f);
        if (wide)
        {
            input.put(INT_MIN);
            input.put(-13);
            for (unsigned i = 0; i < 8; ++i)
                input.put(static_cast<float>(i + 1));
            for (unsigned i = 0; i < 3; ++i)
                input.put<unsigned char>(1);
        }
        else
        {
            input.put<char>(-128);
            input.put<char>(-13);
        }
        input.put(0x12345678u);
        stream.m_pkIstr = &input;
        NiBlendTransformInterpolator blend;
        static_cast<NiObject&>(blend).LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == input.size - sizeof(unsigned));
        assert(blend.m_ucArraySize == 0 && blend.m_ucSingleIdx == 0xff);
        assert(blend.m_cHighPriority == -128 && blend.m_cNextHighPriority == -13);
        assert(blend.m_fSingleTime == 8.f && blend.m_fWeightThreshold == 0.75f && blend.m_uFlags == 2);
    }

    NiPointer<TransformSample> child(new TransformSample);
    {
        NiStream stream;
        assert(stream.RegisterSaveObject(child.m_pObject));
        NiBlendTransformInterpolator blend;
        NiObject& object = blend;
        stream.m_uiNifFileVersion = 0x0a010072; // packed flags, no base group ID
        TransformBlendInput managed;
        managed.put<unsigned char>(5);
        managed.put<unsigned char>(2);
        managed.put(0.25f);
        stream.m_pkIstr = &managed;
        object.LoadBinary(stream);
        assert(managed.GetPosition() == 6 && blend.m_uFlags == 1);
        assert(blend.m_ucArraySize == 2 && blend.m_fWeightThreshold == 0.25f);
        assert(!blend.m_pkInterpArray[0].m_spControllerInterpolator && !blend.m_pkSingleInterpolator);

        TransformBlendInput single;
        single.put<unsigned char>(0);
        single.put<unsigned char>(1);
        single.put(0.125f);
        single.put<unsigned char>(1);
        single.put<unsigned char>(0);
        single.put<char>(3);
        single.put<char>(-128);
        for (float value : {9.f, 1.f, 0.f, 1.f})
            single.put(value);
        single.put(0u); // owning item link
        single.put(0.5f);
        single.put(1.f);
        single.put<char>(3);
        single.put(1.f);
        single.put(0u); // borrowed single link
        stream.m_pkIstr = &single;
        object.LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(single.GetPosition() == 47 && blend.m_ucInterpCount == 1 && blend.m_ucSingleIdx == 0);
        assert(blend.m_pkSingleInterpolator == child.m_pObject && child->GetRefCount() == 3);
        NiQuatTransform out;
        child->pose.m_fScale = -3.f;
        NiInterpolator& receiver = blend;
        assert(receiver.UpdateTransform(5.f, nullptr, out));
        assert(child->sampled == 5.f && out.m_fScale == -3.f && blend.m_fLastTime == 5.f);
    }
    assert(child->GetRefCount() == 1);
}

void checkMultiUpdate()
{
    NiAVObject skip, target, replacement;
    skip.m_uFlags &= ~2;
    target.m_uFlags |= 2;
    NiAVObject* targets[] = {nullptr, &skip, &target};
    NiBlendTransformInterpolator blends[3];
    TransformSample sample;
    for (auto& blend : blends) {
        blend.m_ucInterpCount = 1;
        blend.m_ucSingleIdx = 0;
        blend.m_pkSingleInterpolator = &sample;
    }
    Multi controller;
    controller.m_ppTargetObjects = targets;
    controller.m_pkBlendInterpolators = blends;
    controller.m_usNumInterps = 3;
    controller.m_uiObjectFlags = 0xfff7;
    NiTimeController& dispatch = controller;
    NiUpdateData update(3.25f);
    dispatch.Update(update);
    assert(!sample.calls);
    controller.m_uiObjectFlags |= 8;
    target.m_kLocal.m_fScale = 7.f;
    sample.pose.m_fScale = -2.f;
    sample.success = false;
    dispatch.Update(update);
    assert(sample.calls == 1 && sample.sampled == 3.25f && sample.received == &target);
    assert(target.m_kLocal.m_fScale == 7.f && blends[2].m_fLastTime == 3.25f);
    assert(blends[0].m_fLastTime == -FLT_MAX && blends[1].m_fLastTime == -FLT_MAX);

    sample.success = true;
    sample.pose.m_kTranslate = 4.f;
    sample.pose.y = -5.f;
    sample.pose.z = 6.f;
    // W,X,Y,Z = (2,0,0,2): a non-unit 90-degree rotation about Z.
    sample.pose.m_kRotate = sample.pose.qw = 2.f;
    sample.pose.qy = sample.pose.qz = 0.f;
    update.fTime = 4.5f;
    dispatch.Update(update);
    const auto& local = target.m_kLocal;
    assert(sample.calls == 2 && local.m_fScale == 2.f);
    assert(local.m_Translate.x == 4.f && local.m_Translate.y == -5.f && local.m_Translate.z == 6.f);
    const float rotation[3][3] = {{0,-1,0}, {1,0,0}, {0,0,1}};
    for (unsigned r = 0; r < 3; ++r)
        for (unsigned c = 0; c < 3; ++c)
            assert(std::fabs(local.m_Rotate.m_pEntry[r][c] - rotation[r][c]) < 1.e-6f);

    // A managed blend uses the single time, but still records caller time.
    blends[2].m_uFlags = 1;
    update.fTime = 8.f;
    dispatch.Update(update);
    assert(sample.calls == 2 && blends[2].m_fLastTime == 8.f);
    blends[2].m_fSingleTime = -1.5f;
    sample.pose = NiQuatTransform{};
    sample.pose.m_fScale = -4.f;
    dispatch.Update(update);
    assert(sample.calls == 3 && sample.sampled == -1.5f);
    assert(local.m_fScale == 4.f && local.m_Translate.x == 4.f && local.m_Rotate.m_pEntry[0][1] < -0.99f);

    // A child can replace the raw target during dispatch. Writes use the
    // reloaded slot, not the original object passed into the child.
    sample.slot = &targets[2];
    sample.replacement = &replacement;
    sample.pose.m_fScale = -9.f;
    dispatch.Update(update);
    assert(sample.received == &target && replacement.m_kLocal.m_fScale == 9.f && local.m_fScale == 4.f);
}

void checkWeightedTransforms()
{
    NiAVObject target;
    NiBlendTransformInterpolator blend;
    NiInterpolator& dispatch = blend;
    NiQuatTransform result;
    result.m_fScale = 7.f;
    assert(!dispatch.UpdateTransform(1.f, &target, result));
    assert(result.m_fScale == 7.f && blend.m_fLastTime == 1.f);
    blend.m_uFlags = 4;
    blend.m_ucArraySize = 3;
    blend.m_ucInterpCount = 2;
    auto* items = blend.m_pkInterpArray = new NiBlendInterpolator__InterpArrayItem[3]{};
    auto* a = new TransformSample;
    auto* b = new TransformSample;
    items[0].m_spControllerInterpolator = a;
    items[2].m_spControllerInterpolator = b;
    items[0].m_fWeight = 1.f;
    items[2].m_fWeight = 3.f;
    items[0].m_fEaseSpinner = items[2].m_fEaseSpinner = 1.f;
    a->pose.m_kTranslate = 2.f;
    a->pose.y = 3.f;
    a->pose.z = 4.f;
    b->pose.m_kTranslate = 6.f;
    b->pose.y = -1.f;
    b->pose.z = 8.f;
    a->pose.m_fScale = -2.f;
    a->pose.m_kRotate = 1.f;
    a->pose.qy = a->pose.qz = a->pose.qw = 0.f;
    b->pose.m_kRotate = -0.6f;
    b->pose.qy = b->pose.qz = 0.f;
    b->pose.qw = -0.8f;
    assert(dispatch.UpdateTransform(2.f, &target, result) && !blend.m_uFlags);
    assert(a->sampled == 2.f && b->sampled == 2.f && a->received == &target && b->received == &target);
    assert(items[0].m_fNormalizedWeight == 0.25f && items[2].m_fNormalizedWeight == 0.75f);
    assert(result.m_kTranslate == 5.f && result.y == 0.f && result.z == 7.f);
    assert(result.m_fScale == -2.f); // only the first child supplied scale
    // The second quaternion has negative dot with the first. Align its
    // hemisphere before normalizing the weighted sum (0.7,0,0,0.6).
    assert(std::fabs(result.m_kRotate - 7.f / std::sqrt(85.f)) < 1.e-6f);
    assert(std::fabs(result.qw - 6.f / std::sqrt(85.f)) < 1.e-6f && result.qy == 0.f && result.qz == 0.f);

    blend.m_uFlags = 1;
    items[0].m_fLastEvaluationTime = 9.f;
    items[2].m_fLastEvaluationTime = -3.f;
    a->pose.m_kTranslate = -FLT_MAX;
    assert(dispatch.UpdateTransform(4.f, &target, result));
    assert(a->sampled == 9.f && b->sampled == -3.f && blend.m_fLastTime == 4.f);
    assert(result.m_kTranslate == 6.f && result.y == -1.f && result.z == 8.f && result.m_fScale == -2.f);
    items[0].m_fLastEvaluationTime = -FLT_MAX;
    assert(dispatch.UpdateTransform(5.f, &target, result));
    assert(a->calls == 2 && b->calls == 3 && result.m_fScale == -FLT_MAX && result.m_kTranslate == 6.f);
    b->success = false;
    assert(!dispatch.UpdateTransform(6.f, &target, result));
    assert(result.IsInvalid() && a->calls == 2 && b->calls == 4 && blend.m_fLastTime == 6.f);
}
