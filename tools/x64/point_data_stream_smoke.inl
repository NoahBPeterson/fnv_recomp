#include "ni_target_fixture.inl"

// Retail 0109881C: Point3 owns the position track, not its individual keys.
namespace {
static_assert(sizeof(NiPoint3Interpolator) == 0x20);
static_assert(offsetof(NiPoint3Interpolator, m_kValue) == 0x0c);
static_assert(offsetof(NiPoint3Interpolator, m_spPosData) == 0x18);
static_assert(offsetof(NiPoint3Interpolator, m_uiLastKeyIndex) == 0x1c);

bool PointIs(const NiPoint3& p, float x, float y, float z)
{
    return p.x == x && p.y == y && p.z == z;
}

void CheckPointConstruction()
{
    using PI = NiPoint3Interpolator;
    NiPointer<NiPosData> data(new NiPosData);
    alignas(PI) unsigned char storage[8 + 0x20 + 8];
    auto guards = [&] {
        for (unsigned i = 0; i < 8; ++i)
            assert(storage[i] == 0xcd && storage[8 + 0x20 + i] == 0xcd);
    };
    for (bool pose : {false, true}) {
        std::memset(storage, 0xcd, sizeof(storage));
        auto* object = pose ? new (storage + 8) PI(NiPoint3::ZERO)
                            : new (storage + 8) PI(data.m_pObject);
        guards();
        assert(object->GetRTTI() == &PI::ms_RTTI && object->GetChannelPosed(0) == pose);
        assert(object->m_fLastTime == -FLT_MAX && !object->m_uiLastKeyIndex);
        assert(data->GetRefCount() == (pose ? 1 : 2));
        if (!pose) {
            object->Collapse();
            assert(!object->m_spPosData.m_pObject && !object->GetChannelPosed(0));
        }
        object->~NiPoint3Interpolator();
        guards();
        assert(data->GetRefCount() == 1);
    }

    PI a(NiPoint3::ZERO), b(NiPoint3::ZERO);
    b.m_kValue.y = -0.f;
    assert(a.IsEqual(&b) && !a.IsEqual(nullptr) && !a.IsEqual(data.m_pObject));
    a.m_kValue.z = b.m_kValue.z = std::numeric_limits<float>::quiet_NaN();
    assert(!a.IsEqual(&b));
}

void CheckPointLinks()
{
    NiPointer<NiPosData> old(new NiPosData), replacement(new NiPosData);
    NiPointer<NiObject> owner(new NiPoint3Interpolator(old.m_pObject));
    auto* source = static_cast<NiPoint3Interpolator*>(owner.m_pObject);
    source->m_fLastTime = 42;
    source->m_uiLastKeyIndex = 7;
    {
        NiStream stream;
        assert(owner->RegisterStreamables(stream) && !owner->RegisterStreamables(stream));
        assert(stream.m_kObjects.m_uiSize == 2 && stream.GetLoadedObject(0) == source);
        assert(stream.GetLoadedObject(1) == old.m_pObject && old->GetRefCount() == 3);
        assert(stream.RegisterSaveObject(replacement.m_pObject));
        const unsigned nullID = 0xffffffffu;
        const float xyz[] = {3.5f, -2.f, 7.f};
        auto transfer = [&](unsigned version, unsigned link, NiPosData* expected) {
            SplineTransfer input, output;
            stream.m_uiNifFileVersion = version;
            if (version < 0x0a010072)
                input.Append(&nullID, 4); // base NiObject group ID
            input.Append(xyz, sizeof(xyz));
            input.Append(&link, 4);
            stream.m_pkIstr = &input;
            owner->LoadBinary(stream);
            stream.m_pkIstr = nullptr;
            assert(input.GetPosition() == input.used && input.calls * 4 == input.used);
            assert(source->m_spPosData.m_pObject == expected && PointIs(source->m_kValue, 3.5f, -2, 7));
            assert(!stream.m_kLinkIDs.m_uiUsed); // A49530 resolves immediately
            owner->LinkObject(stream);
            assert(!stream.m_uiLinkIndex && source->m_spPosData.m_pObject == expected);
            assert(source->m_fLastTime == 42 && source->m_uiLastKeyIndex == 7);
            assert(old->GetRefCount() == 2 && replacement->GetRefCount() == (expected ? 3 : 2));
            stream.m_pkOstr = &output;
            owner->SaveBinary(stream);
            stream.m_pkOstr = nullptr;
            assert(output.used == 16 && output.calls == 4);
            assert(!std::memcmp(output.bytes, xyz, sizeof(xyz)) && !std::memcmp(output.bytes + 12, &link, 4));
        };
        transfer(0x0a010071, 2, replacement.m_pObject);
        transfer(0x0a010072, 2, replacement.m_pObject);
        transfer(0x14020007, nullID, nullptr);
    }
    assert(old->GetRefCount() == 1 && replacement->GetRefCount() == 1);
    assert(source->GetChannelPosed(0));
    NiPointer<NiInterpolator> clip(source->CloneForTimeRange(2, 4));
    auto* posed = static_cast<NiPoint3Interpolator*>(clip.m_pObject);
    assert(posed->m_uiLastKeyIndex == 7 && posed->m_fLastTime == -FLT_MAX && source->IsEqual(posed));
}

void CheckPointTrack(NiAnimationKey::KeyType mode)
{
    using K = NiAnimationKey;
    using PI = NiPoint3Interpolator;
    const bool step = mode == K::STEPKEY;
    NiPointer<NiObject> owner(PI::CreateObject());
    auto* source = static_cast<PI*>(owner.m_pObject);
    NiKeyBasedInterpolator& track = *source;
    assert(owner->GetRTTI() == &PI::ms_RTTI && PI::ms_RTTI.m_pkBaseRTTI == &NiKeyBasedInterpolator::ms_RTTI);
    assert(track.IsPoint3ValueSupported() && !track.IsColorAValueSupported());
    assert(track.GetKeyChannelCount() == 1 && track.GetKeyContent(0) == K::POSKEY);
    assert(!track.GetChannelPosed(0) && !track.GetChannelKeys(0) && track.GetKeyType(0) == K::NOINTERP);
    assert(!track.GetColorKeyCount(0) && !track.GetColorKeySize(0));
    NiPoint3 out = NiPoint3::ZERO;
    assert(!track.UpdatePoint3(1, nullptr, out) && PointIs(out, 0, 0, 0) && track.m_fLastTime == -FLT_MAX);
    assert(!track.UpdatePoint3(-FLT_MAX, nullptr, out) && PointIs(out, -FLT_MAX, -FLT_MAX, -FLT_MAX));

    const LinearPositionKey keys[] = {{2, {0, 1, 2}}, {4, {4, 5, 6}}, {6, {12, 13, 14}}};
    auto* values = static_cast<LinearPositionKey*>(NiTrackSampling::AllocateBasicPosition(3));
    std::memcpy(values, keys, sizeof(keys));
    NiPointer<NiPosData> data(new NiPosData);
    data->ReplaceAnim(reinterpret_cast<PositionKeyInterpolator*>(values), 3, mode);
    source->m_spPosData = data;
    track.Collapse();
    assert(data->GetRefCount() == 2 && !track.GetChannelPosed(0));
    assert(track.GetColorKeyCount(0xffff) == 3 && track.GetKeyType(0xffff) == mode);
    assert(track.GetColorKeySize(0) == sizeof(*values) && reinterpret_cast<LinearPositionKey*>(track.GetChannelKeys(0)) == values);
    assert(track.UpdatePoint3(5, nullptr, out) && source->m_uiLastKeyIndex == 1);
    assert(step ? PointIs(out, 4, 5, 6) : PointIs(out, 8, 9, 10));
    values[1].pos.x = 99;
    assert(track.UpdatePoint3(5, nullptr, out) && out.x == (step ? 4 : 8));
    values[1] = keys[1];
    assert(track.UpdatePoint3(3, nullptr, out) && !source->m_uiLastKeyIndex);
    assert(step ? PointIs(out, 0, 1, 2) : PointIs(out, 2, 3, 4));
    assert(track.UpdatePoint3(5, nullptr, out) && source->m_uiLastKeyIndex == 1);
    {
        TestContext cloning;
        NiPointer<NiObject> copy(owner->MakeClone(cloning));
        auto* dst = static_cast<PI*>(copy.m_pObject);
        NiObject* mapped = nullptr;
        assert(NiObject::LookupClone(source, cloning, mapped) && mapped == dst && dst != source);
        assert(owner->IsEqual(dst) && dst->m_spPosData == data && data->GetRefCount() == 3);
        assert(dst->m_uiLastKeyIndex == 1 && dst->m_fLastTime == -FLT_MAX);
        dst->SetPoseValue(out);
        assert(!owner->IsEqual(dst) && dst->GetChannelPosed(0) && dst->m_uiLastKeyIndex == 1);
        assert(data->GetRefCount() == 2);
    }
    {
        NiPointer<NiObject> restored;
        owner->ResolveObjectPointer(restored);
        auto* dst = static_cast<PI*>(restored.m_pObject);
        assert(dst && dst != source && source->IsEqual(dst) && dst->GetRTTI() == &PI::ms_RTTI);
        assert(dst->m_spPosData.m_pObject != data.m_pObject && dst->m_spPosData->m_pkKeys != data->m_pkKeys);
        assert(!dst->m_uiLastKeyIndex && dst->m_fLastTime == -FLT_MAX);
        dst->m_spPosData->m_pkKeys[1].m_kPositionValue.z = 99;
        assert(!source->IsEqual(dst));

        NiPointer<NiInterpolator> clipped(track.CloneForTimeRange(4, 6));
        auto* slice = static_cast<PI*>(clipped.m_pObject);
        assert(slice != source && slice->m_spPosData.m_pObject != data.m_pObject);
        assert(!slice->m_uiLastKeyIndex && slice->GetColorKeyCount(0) == 2 && slice->GetKeyType(0) == mode);
        const auto* result = reinterpret_cast<const LinearPositionKey*>(slice->GetChannelKeys(0));
        assert(result[0].time == 0 && result[1].time == 2 && result[0].pos.x == 4 && result[1].pos.z == 14);
        assert(!std::memcmp(values, keys, sizeof(keys)) && source->m_uiLastKeyIndex == 1);
    }
    assert(data->GetRefCount() == 2);
    track.SetActiveTimeRange(3, 5);
    assert(track.GetColorKeyCount(0) == 5 && source->m_uiLastKeyIndex == 1);
    values = reinterpret_cast<LinearPositionKey*>(track.GetChannelKeys(0));
    assert(values[1].time == 3 && values[1].pos.x == (step ? 0 : 2));
    assert(values[3].time == 5 && values[3].pos.z == (step ? 6 : 10));
    for (unsigned i = 1; i < 5; ++i)
        values[i].pos = values[0].pos;
    track.Collapse();
    assert(track.GetChannelPosed(0) && PointIs(source->m_kValue, 0, 1, 2));
    assert(source->m_uiLastKeyIndex == 1 && track.m_fLastTime == 5 && data->GetRefCount() == 1);
    source->m_spPosData = data;
    owner = static_cast<NiObject*>(nullptr);
    assert(data->GetRefCount() == 1);
}

template<class Receiver>
void CheckPointControllerLink(unsigned version, bool constant)
{
    const bool legacy = version < 0x0a010068;
    NiPointer<NiTimeController> next(new ControllerFixture<>{});
    NiPointer<NiPoint3Interpolator> previous(new NiPoint3Interpolator);
    NiPointer<NiPosData> data(new NiPosData);
    auto* values = static_cast<LinearPositionKey*>(NiTrackSampling::AllocateBasicPosition(2));
    values[0] = {1, {2, 3, 4}};
    values[1] = {3, {2, 3, constant ? 4.f : 8.f}};
    data->ReplaceAnim(reinterpret_cast<PositionKeyInterpolator*>(values), 2, NiAnimationKey::LINKEY);
    NiPointer<NiPoint3Interpolator> direct(new NiPoint3Interpolator(data.m_pObject));
    {
        NiStream stream;
        stream.m_uiNifFileVersion = version;
        assert(stream.RegisterSaveObject(next.m_pObject));
        assert(stream.RegisterSaveObject(legacy ? static_cast<NiObject*>(data.m_pObject) : direct.m_pObject));
        SplineTransfer input;
        const auto put = [&](auto value) { input.Append(&value, sizeof(value)); };
        put(0xffffffffu); // NiObject group
        put(0u); // next
        put(static_cast<unsigned short>(8));
        for (float f : {2.f, .5f, -1.f, 3.f})
            put(f);
        put(0xffffffffu); // no target
        if (!legacy)
            put(static_cast<unsigned char>(1)); // manager-controlled byte
        put(1u);
        stream.m_pkIstr = &input;
        {
            Receiver controller{};
            controller.m_spInterpolator = previous.m_pObject;
            NiObject& object = controller;
            object.LoadBinary(stream);
            // Isolate the link path: omit the unrelated derived flag word
            // and queue the trailing legacy NiPosData ID on the real stream.
            if (legacy)
                stream.ReadLinkID();
            stream.m_pkIstr = nullptr;
            assert(input.GetPosition() == input.used && !stream.m_uiLinkIndex);
            assert(stream.m_kLinkIDs.m_uiUsed == (legacy ? 3 : 2));
            assert(controller.m_spInterpolator.m_pObject == (legacy ? previous.m_pObject : direct.m_pObject));
            assert(previous->GetRefCount() == (legacy ? 2 : 1));
            object.LinkObject(stream);
            assert(stream.m_uiLinkIndex == (legacy ? 3 : 2) && controller.GetNext() == next.m_pObject);
            assert(!controller.m_pkTarget && next->GetRefCount() == 3 && previous->GetRefCount() == 1);
            auto* result = static_cast<NiPoint3Interpolator*>(controller.m_spInterpolator.m_pObject);
            assert(result && result->GetRTTI() == &NiPoint3Interpolator::ms_RTTI);
            assert(result != previous.m_pObject && (result == direct.m_pObject) == !legacy);
            assert(result->GetRefCount() == (legacy ? 1 : 3));
            if (legacy && constant)
                assert(result->GetChannelPosed(0) && PointIs(result->m_kValue, 2, 3, 4));
            else
                assert(result->m_spPosData == data && !result->GetChannelPosed(0));
            assert(data->GetRefCount() == (legacy ? (constant ? 3 : 4) : 2));
        }
        assert(next->GetRefCount() == 2 && data->GetRefCount() == (legacy ? 3 : 2));
    }
    assert(next->GetRefCount() == 1 && direct->GetRefCount() == 1 && data->GetRefCount() == 2);
}

// Use the point fixture's registered linear position callbacks. The scalar
// and Euler callbacks below are the production track registrations.
void CheckTransformTracks()
{
    using K = NiAnimationKey;
    using Data = NiTransformData;
    FnvKeys::RegisterTrack(K::LINKEY);
    FnvKeys::RegisterTrack(K::EULERKEY + K::ROTKEY * FnvKeys::Modes);
    assert(!NiStream::RegisterObjectLoader("NiKeyframeData", Data::CreateObject));
    assert(!NiStream::RegisterObjectLoader("NiTransformData", Data::CreateObject));
    assert(!NiStream::RegisterObjectLoader("NiTransformInterpolator", NiTransformInterpolator::CreateObject));

    struct Transfer final : NiBinaryStream {
        std::vector<unsigned char> bytes;
        Transfer()
        {
            m_pfnRead = [](NiBinaryStream* io, void* p, unsigned n, unsigned* width, unsigned count) {
                const auto& bytes = static_cast<Transfer*>(io)->bytes;
                assert(width && count && n <= bytes.size() && io->GetPosition() <= bytes.size() - n);
                std::memcpy(p, bytes.data() + io->GetPosition(), n);
                return n;
            };
            m_pfnWrite = [](NiBinaryStream* io, const void* p, unsigned n, unsigned*, unsigned) {
                auto* out = static_cast<Transfer*>(io);
                assert(out->bytes.size() == io->GetPosition());
                out->append(p, n);
                return n;
            };
        }
        void append(const void* p, unsigned n)
        {
            auto* bytesIn = static_cast<const unsigned char*>(p);
            bytes.insert(bytes.end(), bytesIn, bytesIn + n);
        }
        void word(unsigned n) { append(&n, sizeof(n)); }
    };
    {
        NiPointer<NiObject> owner(Data::CreateObject());
        auto* data = static_cast<Data*>(owner.m_pObject);
        TestContext context;
        assert(data->GetRTTI() == &Data::ms_RTTI && owner->MakeClone(context) == data);
        assert(!data->m_usNumPosKeys && !data->m_usNumScaleKeys && !data->m_usNumRotKeys);
        Transfer in, out, empty;
        // A single Euler key containing one non-empty axis, followed by
        // two linear positions and two scale keys at distinct timestamps.
        const float angles[] = {2,.25f,6,.75f};
        const float points[] = {2,1,2,3,6,5,6,7};
        const float scale[] = {2,4,6,12};
        in.word(1); in.word(K::EULERKEY);
        in.word(2); in.word(K::LINKEY); in.append(angles, sizeof(angles));
        in.word(0); in.word(0);
        in.word(2); in.word(K::LINKEY); in.append(points, sizeof(points));
        in.word(2); in.word(K::LINKEY); in.append(scale, sizeof(scale));
        NiStream stream;
        stream.m_uiNifFileVersion = 0x14020007;
        stream.m_pkIstr = &in;
        stream.m_pkOstr = &out;
        owner->LoadBinary(stream);
        assert(in.GetPosition() == in.bytes.size() && in.bytes.size() == 104);
        assert(data->m_usNumRotKeys == 1 && data->m_usNumPosKeys == 2 && data->m_usNumScaleKeys == 2);
        assert(data->m_ucRotSize == 72 && data->m_ucPosSize == 16 && data->m_ucScaleSize == 8);
        empty.bytes.resize(12);
        stream.m_pkIstr = &empty;
        owner->LoadBinary(stream);
        owner->SaveBinary(stream);
        assert(empty.GetPosition() == 12 && in.bytes == out.bytes);
        stream.m_pkIstr = stream.m_pkOstr = nullptr;

        NiPointer<NiObject> restored;
        owner->ResolveObjectPointer(restored);
        auto* copy = static_cast<Data*>(restored.m_pObject);
        assert(copy && data != copy && owner->IsEqual(copy));
        assert(copy->m_pkPositionKeys != data->m_pkPositionKeys);
        assert(copy->m_pkScaleKeyArray != data->m_pkScaleKeyArray);
        assert(copy->m_pkRotationKeys != data->m_pkRotationKeys);
        copy->m_pkPositionKeys[1].m_fTime += .5f;
        assert(!owner->IsEqual(copy));
        copy->m_pkPositionKeys[1].m_fTime -= .5f;
        assert(owner->IsEqual(copy));

        NiPointer<NiObject> track(NiTransformInterpolator::CreateObject());
        auto* source = static_cast<NiTransformInterpolator*>(track.m_pObject);
        source->SetTransformData(data);
        source->SetActiveTimeRange(3, 5);
        assert(data->m_usNumPosKeys == 4 && data->m_usNumScaleKeys == 4);
        NiPointer<NiInterpolator> clipped(source->CloneForTimeRange(3, 5));
        auto* slice = static_cast<NiTransformInterpolator*>(clipped.m_pObject)->m_spData.m_pObject;
        assert(slice && slice != data && slice->m_usNumRotKeys == 1 && slice->m_usNumScaleKeys == 2);
        assert(slice->m_usNumPosKeys == 2 && slice->m_pkPositionKeys[0].m_fTime == 0);
        assert(slice->m_pkPositionKeys[1].m_fTime == 2 && slice->m_pkPositionKeys[0].m_kPositionValue.x == 2);
        const auto* values = reinterpret_cast<const FnvKeys::Linear*>(slice->m_pkScaleKeyArray);
        assert(values[0].value == 6 && values[1].value == 10);
        assert(data->m_pkPositionKeys[0].m_fTime == 2 && data->m_usNumPosKeys == 4);
    }
    {
        // Load every position before clamping its WORD count. The scale
        // record immediately after it must still start at the right byte.
        Transfer in;
        in.word(0);
        in.word(65536); in.word(K::LINKEY);
        in.bytes.resize(in.bytes.size() + 65536 * 16);
        in.word(1); in.word(K::LINKEY);
        const float scale[] = {7, 13};
        in.append(scale, sizeof(scale));
        NiStream stream;
        stream.m_uiNifFileVersion = 0x14020007;
        stream.m_pkIstr = &in;
        Data data;
        data.LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(in.GetPosition() == in.bytes.size() && data.m_usNumPosKeys == 65535);
        assert(data.m_usNumScaleKeys == 1 && !std::memcmp(data.m_pkScaleKeyArray, scale, sizeof(scale)));
    }
    NiStream::UnregisterObjectLoader("NiTransformInterpolator");
    NiStream::UnregisterObjectLoader("NiTransformData");
    NiStream::UnregisterObjectLoader("NiKeyframeData");
    std::puts("Win32 transform tracks: R/P/S round-trip, empty rows, 65536-key alignment and independent range copy passed");
}

void CheckPointDataStreams()
{
    using K = NiAnimationKey;
    const auto saved = FnvKeys::registry;
    FnvKeys::registry = {};
    // The legacy POS registration units still use PC data aliases. Install
    // the actual byte-strided production callbacks in the fixture registry.
    for (auto mode : {K::LINKEY, K::STEPKEY}) {
        const unsigned slot = K::POSKEY * FnvKeys::Modes + mode;
        FnvKeys::registry.registered[slot] = true;
        FnvKeys::registry.sizes[slot] = sizeof(LinearPositionKey);
        FnvKeys::Set(slot, FnvKeys::Create, NiTrackSampling::LoadBasicPosition);
        FnvKeys::Set(slot, FnvKeys::Save, NiTrackSampling::SaveBasicPosition);
        FnvKeys::Set(slot, FnvKeys::Allocate, NiTrackSampling::AllocateBasicPosition);
        FnvKeys::Set(slot, FnvKeys::Copy, NiTrackSampling::CopyBasicPosition);
        FnvKeys::Set(slot, FnvKeys::Delete, NiStepPosKey_DeleteArray);
        FnvKeys::Set(slot, FnvKeys::Fill, NiNoInterp::Fill);
        FnvKeys::Set(slot, FnvKeys::Equal, Object_AreDataEqual_Thunk);
        FnvKeys::Set(slot, FnvKeys::Insert, mode == K::LINKEY ?
                     NiTrackSampling::InsertLinearPosition : NiTrackSampling::InsertStepPosition);
        FnvKeys::Set(slot, FnvKeys::Interpolate, mode == K::LINKEY ?
                     NiLinPosKey_Interpolate : NiStepPosKey_Interpolate);
    }
    assert(!NiStream::RegisterObjectLoader("NiPoint3Interpolator", NiPoint3Interpolator::CreateObject));
    assert(!NiStream::RegisterObjectLoader("NiPosData", NiPosData::CreateObject));
    CheckPointConstruction();
    CheckTransformTracks();
    CheckPointLinks();
    CheckPointTrack(K::LINKEY);
    CheckPointTrack(K::STEPKEY);
    for (unsigned version : {0x0a010067u, 0x0a010068u})
        for (bool constant : {false, true}) {
            CheckPointControllerLink<PointLightLink>(version, constant);
            CheckPointControllerLink<PointMaterialLink>(version, constant);
        }
    std::puts("Win32 light/material link bodies: queued data, immediate interpolators, collapse and refs passed");
    NiStream::UnregisterObjectLoader("NiPosData");
    NiStream::UnregisterObjectLoader("NiPoint3Interpolator");
    FnvKeys::registry = saved;
    std::puts("Win32 Point3 interpolator: guarded layout, immediate links, sampling, clones and collapse passed");
}
}
