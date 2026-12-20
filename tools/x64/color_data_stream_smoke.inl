// Exercise the real NiColorData vtable with the same providers as CRT
// registrations A2A4D0 (linear) and A2D140 (step). Neither uses a Fill pass.
namespace {
void CheckColorInsertion(NiAnimationKey::KeyType mode)
{
    using namespace NiTrackSampling;
    const unsigned slot = NiAnimationKey::COLORKEY * FnvKeys::Modes + mode;
    const bool step = mode == NiAnimationKey::STEPKEY;
    const auto& table = FnvKeys::registry;
    const auto insert = reinterpret_cast<InsertCallback>(table.functions[FnvKeys::Insert][slot]);
    assert(insert == (step ? InsertStepColor : InsertLinearColor));
    assert(table.registered[slot] && table.sizes[slot] == sizeof(TrackColorKey));
    assert(!table.functions[FnvKeys::Fill][slot]);
    auto equal = [](NiColorA c, float r, float g, float b, float a) {
        return c.r == r && c.g == g && c.b == b && c.a == a;
    };

    // Adjacent intervals, rewind, exact endpoints and the time sentinel.
    const TrackColorKey keys[] = {{2,{1,2,3,4}}, {6,{5,6,7,8}}, {10,{9,10,11,12}}};
    unsigned cursor = 0;
    auto sample = [&](float t) { return NiTrackSampling::Color(t, keys, mode, 3, cursor, sizeof(*keys)); };
    assert(equal(sample(6), 5,6,7,8) && cursor == 0);
    assert(equal(sample(10), 9,10,11,12) && cursor == 1);
    assert(equal(sample(-FLT_MAX), 1,2,3,4) && cursor == 1);
    assert(equal(sample(6), 5,6,7,8) && cursor == 1);
    assert(equal(sample(2), 1,2,3,4) && cursor == 0);
    assert(equal(ColorClamped(1, keys, mode, 3, sizeof(*keys)), 1,2,3,4));
    assert(equal(ColorClamped(11, keys, mode, 3, sizeof(*keys)), 9,10,11,12));
    assert(equal(ColorClamped(7, nullptr, mode, 0, sizeof(*keys)), 0,0,0,1));

    void* data = nullptr;
    unsigned count = 0;
    assert(insert(2, &data, &count) && count == 1);
    auto* first = static_cast<TrackColorKey*>(data);
    assert(first->color[0] == 0.f && first->color[1] == 0.f && first->color[2] == 0.f && first->color[3] == 1.f);
    *first = keys[0];
    assert(insert(6, &data, &count) && count == 2);
    static_cast<TrackColorKey*>(data)[1] = keys[1];
    assert(insert(4, &data, &count) && count == 3);
    auto* result = static_cast<TrackColorKey*>(data);
    const TrackColorKey middle = {4,{3,4,5,6}};
    assert(result[1].time == 4 && !std::memcmp(result[1].color, step ? keys[0].color : middle.color, 16));
    assert(!std::memcmp(result, keys, sizeof(*keys)) && !std::memcmp(result + 2, keys + 1, sizeof(*keys)));
    assert(!insert(4, &data, &count) && data == result && count == 3);
    NiStepPosKey_DeleteArray(data);
}

// Exercise the real factory, channel vtable, ordinary clone and stream-based
// clip. A regular clone shares NiColorData; clipping must not mutate it.
void CheckColorInterpolator(NiAnimationKey::KeyType mode)
{
    using CI = NiColorInterpolator;
    const NiColorA red(1, 0, 0, .25f), blue(0, 0, 1, .75f);
    NiPointer<NiObject> owner(CI::CreateObject());
    auto* source = static_cast<CI*>(owner.m_pObject);
    NiKeyBasedInterpolator& track = *source;
    assert(owner->GetRTTI() == &CI::ms_RTTI && track.IsColorAValueSupported());
    assert(track.GetKeyChannelCount() == 1 && track.GetKeyContent(0) == NiAnimationKey::COLORKEY);
    assert(!track.GetChannelPosed(0) && !track.GetChannelKeys(0));
    assert(!track.GetColorKeyCount(0) && !track.GetColorKeySize(0));
    assert(track.GetKeyType(0) == NiAnimationKey::NOINTERP);
    NiColorA out = red;
    assert(!track.UpdateColorA(1, nullptr, out) && out == red && track.m_fLastTime == -FLT_MAX);
    assert(!track.UpdateColorA(-FLT_MAX, nullptr, out) && out == NiInterpolator::INVALID_COLOR);
    CI posed(red);
    assert(posed.GetChannelPosed(0) && posed.UpdateColorA(1, nullptr, out) && out == red);
    NiPointer<NiColorData> data(new NiColorData);
    assert(data->GetRefCount() == 1);
    {
        CI empty(data.m_pObject);
        assert(data->GetRefCount() == 2);
        empty.Collapse();
        assert(!empty.m_spColorData.m_pObject && empty.m_kColorValue == NiInterpolator::INVALID_COLOR);
    }
    assert(data->GetRefCount() == 1);
    source->SetColorData(data.m_pObject);
    const TrackColorKey keys[] = {{2,{1,0,0,.25f}}, {4,{0,0,1,.75f}}, {6,{1,0,0,.25f}}};
    const auto slot = NiAnimationKey::COLORKEY * FnvKeys::Modes + mode;
    using Allocate = void* (__cdecl*)(unsigned);
    auto allocate = FnvKeys::View<Allocate>{FnvKeys::Allocate, 0}[slot];
    auto* values = static_cast<TrackColorKey*>(allocate(3));
    std::memcpy(values, keys, sizeof(keys));
    source->ReplaceKeys(reinterpret_cast<ColorAnimationKey*>(values), 3, mode);
    assert(data->GetRefCount() == 2 && track.GetColorKeyCount(0) == 3 && track.GetKeyType(0) == mode);
    assert(track.GetColorKeySize(0) == sizeof(*values) && !track.GetChannelPosed(0));
    assert(reinterpret_cast<TrackColorKey*>(track.GetChannelKeys(0)) == values);
    track.Collapse();
    assert(source->m_spColorData == data && track.UpdateColorA(5, nullptr, out));
    assert(out == (mode == NiAnimationKey::STEPKEY ? blue : NiColorA(.5f,0,.5f,.5f)));
    assert(source->m_uiLastIdx == 1 && track.m_fLastTime == 5);
    {
        TestContext cloning;
        NiPointer<NiObject> copy(owner->MakeClone(cloning));
        auto* dst = static_cast<CI*>(copy.m_pObject);
        NiObject* mapped = nullptr;
        assert(NiObject::LookupClone(source, cloning, mapped) && mapped == dst && dst != source);
        assert(owner->IsEqual(dst) && dst->m_spColorData == data && data->GetRefCount() == 3);
        assert(dst->m_uiLastIdx == 1 && dst->m_fLastTime == -FLT_MAX);
        dst->SetColorValue(red);
        assert(!owner->IsEqual(dst) && !dst->m_spColorData.m_pObject && dst->m_uiLastIdx == 1);
    }
    assert(data->GetRefCount() == 2);
    {
        NiPointer<NiObject> restored;
        owner->ResolveObjectPointer(restored);
        auto* saved = static_cast<CI*>(restored.m_pObject);
        assert(saved && saved != source && saved->GetRTTI() == &CI::ms_RTTI && source->IsEqual(saved));
        assert(saved->m_spColorData.m_pObject != data.m_pObject && saved->m_spColorData->m_pkKeys != data->m_pkKeys);
        assert(!saved->m_uiLastIdx && saved->m_fLastTime == -FLT_MAX);
        NiPointer<NiInterpolator> clipped(track.CloneForTimeRange(4, 6));
        auto* dst = static_cast<CI*>(clipped.m_pObject);
        assert(dst != source && dst->m_spColorData.m_pObject != data.m_pObject);
        assert(!dst->m_uiLastIdx && dst->GetColorKeyCount(0) == 2 && dst->GetKeyType(0) == mode);
        const auto* result = reinterpret_cast<const TrackColorKey*>(dst->GetChannelKeys(0));
        assert(result[0].time == 0 && result[1].time == 2 && !std::memcmp(result[0].color, &blue, sizeof(blue)));
        assert(!std::memcmp(values, keys, sizeof(keys)) && source->m_uiLastIdx == 1);
    }
    assert(data->GetRefCount() == 2);
    values[1] = keys[0];
    values[1].time = 4;
    track.Collapse();
    assert(track.GetChannelPosed(0) && source->m_kColorValue == red && data->GetRefCount() == 1);
    source->SetColorData(data.m_pObject);
    assert(source->m_uiLastIdx == 1);
    owner = static_cast<NiObject*>(nullptr);
    assert(data->GetRefCount() == 1);
}

void CheckColorDataStreams()
{
    using ColorKey = NiAnimationKey;
    const auto saved = FnvKeys::registry;
    FnvKeys::registry = {};
    assert(CrtCallbackStatus_FillMemory_00a299f0() == 1);
    assert(NiStepPosKey_DeleteArray_FillMemory_00a2a4d0() == 1);
    assert(Object_ComputeValue_00a2d140() == 1);
    assert(NiStepPosKey_DeleteArray_FillMemory_00a2a4d0() == 0);
    assert(Object_ComputeValue_00a2d140() == 0);
    CheckColorInsertion(ColorKey::LINKEY);
    CheckColorInsertion(ColorKey::STEPKEY);
    assert(!NiStream::RegisterObjectLoader("NiColorInterpolator", NiColorInterpolator::CreateObject));
    assert(!NiStream::RegisterObjectLoader("NiColorData", NiColorData::CreateObject));
    CheckColorInterpolator(ColorKey::LINKEY);
    CheckColorInterpolator(ColorKey::STEPKEY);
    CheckExtraControllerStreams();
    NiStream::UnregisterObjectLoader("NiColorData");
    NiStream::UnregisterObjectLoader("NiColorInterpolator");
    std::puts("Win32 color interpolator: factories, channels, stream copy, shared and clipped clones, collapse and release passed");

    const TrackColorKey records[] = {{1.f, {.25f, 0.f, 2.f, .5f}}, {5.f, {1.f, -1.f, .25f, 0.f}}};
    auto load = [&](NiObject* target, ColorKey::KeyType mode, unsigned count) {
        SplineTransfer input;
        input.Append(&count, sizeof(count));
        if (count) {
            input.Append(&mode, sizeof(mode));
            input.Append(records, count * sizeof(TrackColorKey));
        }
        NiStream stream;
        stream.m_uiNifFileVersion = 0x14020007;
        stream.m_pkIstr = &input;
        target->LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == input.used && input.calls * 4 == input.used);
        SplineTransfer output;
        stream.m_pkOstr = &output;
        target->SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        if (count) {
            assert(output.calls == input.calls && output.used == input.used);
            assert(!std::memcmp(output.bytes, input.bytes, input.used));
        }
    };
    auto block = [](NiColorData* data) {
        auto* address = reinterpret_cast<unsigned char*>(data->m_pkKeys) - sizeof(unsigned);
        assert(FnvMemory::Size(address) >= sizeof(unsigned) + 2 * sizeof(TrackColorKey));
        assert(*reinterpret_cast<const unsigned*>(address) == 2);
        return address;
    };
    for (auto mode : {ColorKey::LINKEY, ColorKey::STEPKEY}) {
        NiPointer<NiObject> first(NiColorData::CreateObject()), second(NiColorData::CreateObject());
        auto* lhs = static_cast<NiColorData*>(first.m_pObject);
        auto* rhs = static_cast<NiColorData*>(second.m_pObject);
        assert(lhs && rhs && lhs != rhs && lhs->GetRTTI() == &NiColorData::ms_RTTI);
        assert(!lhs->m_pkKeys && !lhs->m_uiNumKeys && lhs->m_eType == ColorKey::NOINTERP);
        load(lhs, mode, 2);
        load(rhs, mode, 2);
        assert(lhs->m_eType == mode && lhs->m_uiNumKeys == 2 && lhs->m_ucKeySize == 20);
        assert(first->IsEqual(rhs) && !std::memcmp(lhs->m_pkKeys, records, sizeof(records)));
        auto* old = block(lhs);
        load(lhs, mode, 0);
        assert(block(lhs) == old && first->IsEqual(rhs));
        auto* keys = reinterpret_cast<TrackColorKey*>(rhs->m_pkKeys);
        keys[1].color[3] = .125f;
        assert(!first->IsEqual(rhs));
        keys[1].color[3] = 0.f;
        keys[0].time = -1.f;
        assert(!first->IsEqual(rhs));
        load(lhs, mode == ColorKey::LINKEY ? ColorKey::STEPKEY : ColorKey::LINKEY, 2);
        assert(!FnvMemory::Size(old));
        auto* replacement = block(lhs);
        lhs->ReplaceAnim(nullptr, 0, mode);
        assert(!FnvMemory::Size(replacement) && !lhs->m_pkKeys && !lhs->m_uiNumKeys);
        assert(lhs->m_eType == ColorKey::NOINTERP && !lhs->m_ucKeySize);
        auto* finalBlock = block(rhs);
        second = static_cast<NiObject*>(nullptr);
        assert(!FnvMemory::Size(finalBlock));
    }
    FnvKeys::registry = saved;
}
}
