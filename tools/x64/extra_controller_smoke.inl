// Isolate the named controller stream path. The base lifetime runs the real
// smart-pointer and string destructors; unrelated virtual calls must abort.

#define UNTESTED(method) method { std::abort(); }
#ifndef TEST_TRANSFORM_CONTROLLER
UNTESTED(const NiRTTI* NiTimeController::GetRTTI() const)
UNTESTED(bool NiTimeController::RegisterStreamables(NiStream&))
#endif
#ifndef TEST_TRANSFORM_CONTROLLER
UNTESTED(void NiTimeController::ProcessClone(CloningProcess&))
UNTESTED(void NiTimeController::SetTarget(NiObjectNET*))
#endif
UNTESTED(void NiTimeController::Start(float))
UNTESTED(void NiTimeController::Stop())
UNTESTED(void NiTimeController::Update(NiUpdateData&))
UNTESTED(float NiTimeController::ComputeScaledTime(float))
#ifndef TEST_TRANSFORM_CONTROLLER
UNTESTED(void NiTimeController::SaveBinary(NiStream&))
UNTESTED(bool NiTimeController::IsEqual(NiObject*) const)
UNTESTED(bool NiSingleInterpController::TargetIsRequiredType() const)
#endif
UNTESTED(void NiTimeController::GetViewerStrings(NiViewerStringsArray*))
#define UNTESTED_INTERP(T) \
    UNTESTED(const NiRTTI* T::GetRTTI() const) \
    UNTESTED(unsigned short T::GetTargetCount() const) \
    UNTESTED(const char* T::GetTargetName(unsigned short) const) \
    UNTESTED(unsigned short T::GetTargetIndex(const char*) const) \
    UNTESTED(unsigned short T::GetTargetIndex(const NiFixedString&) const) \
    UNTESTED(NiInterpolator* T::GetInterpolator(unsigned short) const) \
    UNTESTED(void T::AdvanceControllerTime()) \
    UNTESTED(void T::SetActiveTimeRange(float, float))
UNTESTED(const NiRTTI* NiInterpController::GetRTTI() const)
#ifndef TEST_TRANSFORM_CONTROLLER
UNTESTED(void NiInterpController::AdvanceControllerTime())
#endif
UNTESTED_INTERP(NiSingleInterpController)
#undef UNTESTED_INTERP
#ifndef TEST_TRANSFORM_CONTROLLER
UNTESTED(const char* NiInterpController::GetControllerID() const)
#endif
UNTESTED(NiInterpolator* NiInterpController::GetInterpolatorAtIndex(unsigned short))
UNTESTED(void NiInterpController::SetInterpolatorForTarget(NiInterpolator*, unsigned short))
UNTESTED(NiBlendInterpolator* NiInterpController::GetBlendInterpolator(unsigned short, bool, bool, float, unsigned char))
UNTESTED(bool NiInterpController::ControlsTransform(NiInterpolator*, unsigned short) const)
#ifndef TEST_TRANSFORM_CONTROLLER
UNTESTED(bool NiSingleInterpController::RegisterStreamables(NiStream&))
UNTESTED(void NiSingleInterpController::SaveBinary(NiStream&))
UNTESTED(bool NiSingleInterpController::IsEqual(NiObject*) const)
UNTESTED(void NiSingleInterpController::GetViewerStrings(NiViewerStringsArray*))
#endif
UNTESTED(void NiSingleInterpController::ProcessClone(CloningProcess&))
UNTESTED(bool NiSingleInterpController::TargetIsRequired(NiObjectNET*) const)
UNTESTED(bool NiExtraDataController::IsEqual(NiObject*) const)
UNTESTED(void NiColorExtraDataController::SetInterpolatorForTarget(NiInterpolator*, unsigned short))
UNTESTED(bool NiFloatsExtraDataController::IsEqual(NiObject*) const)
UNTESTED(const NiRTTI* NiFloatsExtraDataPoint3Controller::GetRTTI() const)
#undef UNTESTED

namespace {
static_assert(sizeof(NiColorExtraDataController) == 0x40);
static_assert(sizeof(NiFloatsExtraDataController) == 0x48 && sizeof(NiFloatsExtraDataPoint3Controller) == 0x48);
static_assert(offsetof(NiSingleInterpController, m_spInterpolator) == 0x34);
static_assert(offsetof(NiExtraDataController, m_kExtraDataName) == 0x38);
static_assert(offsetof(NiExtraDataController, m_spExtraData) == 0x3c);
static_assert(offsetof(NiFloatsExtraDataController, m_iFloatsExtraDataIndex) == 0x40);
static_assert(offsetof(NiFloatsExtraDataPoint3Controller, m_iFloatsExtraDataIndex) == 0x40);

struct ControllerRecord
{
    unsigned version;
    unsigned short expectedFlags;
    int managerByte; // -1: manager controlled is not a separate field.
};

constexpr int extraIndex = -0x1234567;
constexpr char extraName[] = "GlowColor";

void MakeExtraRecord(SplineTransfer& input, NiStream& stream, ControllerRecord record,
                     unsigned object, bool indexed, bool legacyLink)
{
    const auto append = [&](auto value) { input.Append(&value, sizeof(value)); };
    stream.m_pkIstr = &input;
    stream.m_uiNifFileVersion = record.version;
    if (record.version >= 0x05000006 && record.version < 0x0a010072)
        append(0xffffffffu);
    append(0u); // next controller
    append(static_cast<unsigned short>(0x01bd));
    append(2.5f);
    append(-0.5f);
    append(-3.f);
    append(7.f);
    append(0xffffffffu); // no target
    if (record.managerByte >= 0)
        append(static_cast<unsigned char>(record.managerByte));
    if (record.version >= 0x0a010068)
        append(object);
    if (record.version < 0x14010001) {
        append(static_cast<unsigned>(sizeof(extraName) - 1));
        input.Append(extraName, sizeof(extraName) - 1);
    } else {
        assert(stream.RegisterFixedString(NiFixedString("Other")));
        assert(stream.RegisterFixedString(NiFixedString(extraName)));
        append(1u);
    }
    if (indexed)
        append(extraIndex);
    if (legacyLink)
        append(object);
}

void CheckExtraLoad(NiExtraDataController& controller, NiStream& stream,
                    SplineTransfer& input, ControllerRecord record, unsigned links)
{
    FnvNif::AssignFixedString(controller.m_kExtraDataName, NiFixedString("Previous"));
    NiObject& object = controller;
    object.LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(input.GetPosition() == input.used);
    assert(stream.m_uiLinkIndex == 0 && stream.m_kLinkIDs.m_uiUsed == links);
    assert(stream.m_kLinkIDs.m_pBase[0] == 0 && stream.m_kLinkIDs.m_pBase[1] == 0xffffffffu);
    assert(!controller.GetNext() && !controller.m_pkTarget && !controller.m_spExtraData.m_pObject);
    assert(controller.m_uiObjectFlags == record.expectedFlags);
    assert(controller.m_fFrequency == 2.5f && controller.m_fPhase == -0.5f);
    assert(controller.m_fLoKeyTime == -3 && controller.m_fHiKeyTime == 7);
    assert(controller.m_kExtraDataName.m_kHandle == NiFixedString(extraName).m_kHandle);
}

void CheckColorController(ControllerRecord record)
{
    const bool legacy = record.version < 0x0a010068;
    const NiColorA value(.25f, .5f, .75f, 1);
    NiPointer<NiColorExtraDataController> next(new NiColorExtraDataController{});
    NiPointer<NiColorInterpolator> old(new NiColorInterpolator);
    NiPointer<NiColorInterpolator> direct(new NiColorInterpolator(value));
    NiPointer<NiColorData> data(new NiColorData);
    SplineTransfer input;
    NiStream stream;
    assert(stream.RegisterSaveObject(next.m_pObject));
    if (legacy) {
        const TrackColorKey keys[] = {{1, {.25f,.5f,.75f,1}}, {3, {.25f,.5f,.75f,1}}};
        auto* values = NiTrackSampling::AllocateLinearColor(2);
        std::memcpy(values, keys, sizeof(keys));
        data->ReplaceAnim(static_cast<ColorAnimationKey*>(values), 2, NiAnimationKey::LINKEY);
        assert(stream.RegisterSaveObject(data.m_pObject));
    } else {
        assert(stream.RegisterSaveObject(direct.m_pObject));
    }
    MakeExtraRecord(input, stream, record, 1, false, legacy);
    {
        NiColorExtraDataController controller{};
        controller.m_spInterpolator = old.m_pObject;
        CheckExtraLoad(controller, stream, input, record, legacy ? 3 : 2);
        assert(controller.m_spInterpolator.m_pObject == (legacy ? old.m_pObject : direct.m_pObject));
        assert(old->GetRefCount() == (legacy ? 2 : 1));
        if (legacy)
            assert(stream.m_kLinkIDs.m_pBase[2] == 1);
        NiObject& object = controller;
        object.LinkObject(stream);
        assert(stream.m_uiLinkIndex == (legacy ? 3 : 2) && controller.GetNext() == next.m_pObject);
        assert(next->GetRefCount() == 3 && old->GetRefCount() == 1);
        auto* color = static_cast<NiColorInterpolator*>(controller.m_spInterpolator.m_pObject);
        assert(color && color->GetRTTI() == &NiColorInterpolator::ms_RTTI);
        assert(color->GetChannelPosed(0) && color->m_kColorValue == value && !color->m_spColorData.m_pObject);
        if (legacy)
            assert(color != old.m_pObject && data->GetRefCount() == 2 && color->GetRefCount() == 1);
        else
            assert(color == direct.m_pObject && direct->GetRefCount() == 3);
        object.PostLinkObject(stream);
        assert(!controller.m_spExtraData.m_pObject);
    }
    assert(next->GetRefCount() == 2 && direct->GetRefCount() == (legacy ? 1 : 2));
}

template<class Controller>
void CheckIndexedController(ControllerRecord record, bool legacyLink)
{
    NiPointer<NiColorExtraDataController> next(new NiColorExtraDataController{});
    SplineTransfer input;
    NiStream stream;
    assert(stream.RegisterSaveObject(next.m_pObject));
    MakeExtraRecord(input, stream, record, 0xffffffffu, true, legacyLink);
    Controller controller{};
    FnvNif::AssignFixedString(controller.m_kCtlrID, NiFixedString("Cached"));
    CheckExtraLoad(controller, stream, input, record, legacyLink ? 3 : 2);
    assert(controller.m_iFloatsExtraDataIndex == extraIndex);
    assert(controller.m_kCtlrID.m_kHandle == NiFixedString("Cached").m_kHandle);
    if (legacyLink)
        assert(stream.m_kLinkIDs.m_pBase[2] == 0xffffffffu);
}

using CreateBlend = NiBlendInterpolator* (__thiscall*)(NiInterpController*, unsigned short, bool, bool,
                                                       float, unsigned char);
using AcceptsBlend = bool (__thiscall*)(const NiInterpController*, NiInterpolator*, unsigned short);

void CheckColorBlend()
{
    NiColorExtraDataController controller{};
    auto** slots = *reinterpret_cast<void***>(&controller);
    auto create = reinterpret_cast<CreateBlend>(slots[55]);
    auto accepts = reinterpret_cast<AcceptsBlend>(slots[57]);
    using Update = bool (__thiscall*)(NiInterpolator*, float, NiObjectNET*, NiColorA&);
    NiBSplineColorInterpolator spline;
    NiFloatInterpolator scalar(0.f);
    const NiColorA first(1.f, .5f, 0.f, .125f), second(0.f, .25f, 1.f, .625f);
    NiPointer<NiColorInterpolator> a(new NiColorInterpolator(first)), b(new NiColorInterpolator(second));
    for (bool managed : {false, true}) {
        const unsigned short channel = managed ? 0xffff : 0;
        const unsigned char size = managed ? 0x81 : 2;
        const float threshold = managed ? .125f : .0625f;
        // A4FA70 ignores the channel and accumulation arguments, including on a high-bit size.
        NiPointer<NiBlendInterpolator> blend(create(&controller, channel, managed, !managed, threshold, size));
        assert(blend && blend->GetRefCount() == 1 && blend->GetRTTI() == &NiBlendColorInterpolator::ms_RTTI);
        assert(blend->m_uFlags == (managed ? 1 : 0) && blend->m_fWeightThreshold == threshold);
        assert(blend->m_ucArraySize == size && blend->m_pkInterpArray);
        assert(!blend->m_pkInterpArray[size - 1].m_spControllerInterpolator.m_pObject);
        auto* color = static_cast<NiBlendColorInterpolator*>(blend.m_pObject);
        assert(color->m_kColorValue == NiInterpolator::INVALID_COLOR && !color->m_bValidValue);
        assert(accepts(&controller, a.m_pObject, channel) && accepts(&controller, &spline, channel));
        assert(accepts(&controller, color, channel) && !accepts(&controller, &scalar, channel));

        auto update = reinterpret_cast<Update>((*reinterpret_cast<void***>(color))[36]);
        assert(blend->AddInterpolatorItem(a.m_pObject, .25f, 0, 1.f) == 0 && a->GetRefCount() == 2);
        NiColorA value = second;
        if (managed) {
            assert(!update(color, 10.f, nullptr, value) && value == second);
            blend->m_fSingleTime = 6.f;
        }
        assert(update(color, 10.f, nullptr, value) && value == first && !color->m_bValidValue);
        assert(a->m_fLastTime == (managed ? 6.f : 10.f));
        assert(blend->AddInterpolatorItem(b.m_pObject, .75f, 0, 1.f) == 1 && b->GetRefCount() == 2);
        if (managed) {
            blend->m_pkInterpArray[0].m_fLastEvaluationTime = 7.f;
            blend->m_pkInterpArray[1].m_fLastEvaluationTime = 8.f;
        }
        assert(update(color, 11.f, nullptr, value) && color->m_bValidValue);
        assert(value == NiColorA(.25f, .3125f, .75f, .5f) && color->m_kColorValue == value);
        assert(a->m_fLastTime == (managed ? 7.f : 11.f) && b->m_fLastTime == (managed ? 8.f : 11.f));
        assert(blend->m_fLastTime == 11.f);
        blend->RemoveInterpolatorAt(1);
        assert(b->GetRefCount() == 1);
    }
    assert(a->GetRefCount() == 1 && !controller.m_spInterpolator);
}

void CheckPoint3Blend()
{
    NiFloatsExtraDataPoint3Controller controller{};
    auto** slots = *reinterpret_cast<void***>(&controller);
    auto create = reinterpret_cast<CreateBlend>(slots[55]);
    auto accepts = reinterpret_cast<AcceptsBlend>(slots[57]);
    using Update = bool (__thiscall*)(NiInterpolator*, float, NiObjectNET*, NiPoint3&);
    NiBSplinePoint3Interpolator spline;
    NiColorInterpolator color;
    const NiPoint3 first(4.f, -2.f, 0.f), second(0.f, 6.f, 1.f), mixed(1.f, 4.f, .75f);
    NiPointer<NiPoint3Interpolator> a(new NiPoint3Interpolator(first)), b(new NiPoint3Interpolator(second));
    for (bool managed : {false, true}) {
        const unsigned short channel = managed ? 0xffff : 0;
        const unsigned char size = managed ? 0x82 : 2;
        const float threshold = managed ? .125f : .0625f;
        // A4EAA0 forwards the managed flag, threshold and byte size to A55A10.
        NiPointer<NiBlendInterpolator> blend(create(&controller, channel, managed, !managed, threshold, size));
        assert(blend && blend->GetRefCount() == 1 && blend->GetRTTI() == &NiBlendPoint3Interpolator::ms_RTTI);
        assert(blend->GetRTTI()->m_pkBaseRTTI == &NiBlendInterpolator::ms_RTTI);
        assert(blend->m_uFlags == (managed ? 1 : 0) && blend->m_fWeightThreshold == threshold);
        assert(blend->m_ucArraySize == size && blend->m_pkInterpArray);
        assert(!blend->m_pkInterpArray[size - 1].m_spControllerInterpolator.m_pObject);
        auto* point = static_cast<NiBlendPoint3Interpolator*>(blend.m_pObject);
        assert(NiInterpolator::INVALID_POINT3 == point->m_kPoint3Value && !point->m_bValidValue);
        assert(accepts(&controller, a.m_pObject, channel) && accepts(&controller, &spline, channel));
        assert(accepts(&controller, point, channel) && !accepts(&controller, &color, channel));

        auto update = reinterpret_cast<Update>((*reinterpret_cast<void***>(point))[37]);
        assert(blend->AddInterpolatorItem(a.m_pObject, .25f, 0, 1.f) == 0 && a->GetRefCount() == 2);
        NiPoint3 value = second;
        if (managed) {
            assert(!update(point, 10.f, nullptr, value) && second == value);
            blend->m_fSingleTime = 6.f;
        }
        assert(update(point, 10.f, nullptr, value) && first == value && !point->m_bValidValue);
        assert(first == point->m_kPoint3Value && a->m_fLastTime == (managed ? 6.f : 10.f));
        assert(blend->AddInterpolatorItem(b.m_pObject, .75f, 0, 1.f) == 1 && b->GetRefCount() == 2);
        if (managed) {
            blend->m_pkInterpArray[0].m_fLastEvaluationTime = 7.f;
            blend->m_pkInterpArray[1].m_fLastEvaluationTime = 8.f;
        }
        assert(update(point, 11.f, nullptr, value) && point->m_bValidValue);
        assert(mixed == value && mixed == point->m_kPoint3Value && blend->m_fLastTime == 11.f);
        assert(a->m_fLastTime == (managed ? 7.f : 11.f) && b->m_fLastTime == (managed ? 8.f : 11.f));
        blend->RemoveInterpolatorAt(1);
        assert(b->GetRefCount() == 1);
    }
    assert(a->GetRefCount() == 1 && !controller.m_spInterpolator);
}

void CheckIndexedBlend(NiInterpController& controller, NiInterpolator* pose)
{
    auto** slots = *reinterpret_cast<void***>(&controller);
    auto create = reinterpret_cast<CreateBlend>(slots[55]);
    auto accepts = reinterpret_cast<AcceptsBlend>(slots[57]);
    NiBSplineFloatInterpolator spline;
    NiColorInterpolator color;
    for (bool managed : {false, true}) {
        const unsigned short channel = managed ? 0xffff : 0;
        const unsigned char size = managed ? 3 : 0;
        const float threshold = managed ? 0.375f : 0.125f;
        NiPointer<NiBlendInterpolator> blend(create(&controller, channel, managed, !managed, threshold, size));
        assert(blend && blend->GetRefCount() == 1 && blend->GetRTTI() == &NiBlendFloatInterpolator::ms_RTTI);
        assert(blend->m_uFlags == (managed ? 1 : 0) && blend->m_fWeightThreshold == threshold);
        assert(blend->m_ucArraySize == size && (blend->m_pkInterpArray != nullptr) == (size != 0));
        assert(!blend->m_ucInterpCount && blend->m_ucSingleIdx == 0xff);
        assert(static_cast<NiBlendFloatInterpolator*>(blend.m_pObject)->m_fFloatValue == -FLT_MAX);
        // Slot 57 checks float support, not a particular key type or RTTI.
        assert(accepts(&controller, pose, channel) && accepts(&controller, blend.m_pObject, channel));
        assert(accepts(&controller, &spline, channel) && !accepts(&controller, &color, channel));
        assert(blend->AddInterpolatorItem(pose, 1.f, 0, 1.f) == 0 && pose->GetRefCount() == 2);
        float value = 42.f;
        if (managed) {
            assert(!blend->UpdateFloat(10.f, nullptr, value) && value == 42.f);
            blend->m_fSingleTime = 6.f;
        }
        assert(blend->UpdateFloat(10.f, nullptr, value) && value == -9.f);
        assert(blend->m_fLastTime == 10.f && pose->m_fLastTime == (managed ? 6.f : 10.f));
        blend->RemoveInterpolatorAt(0);
        assert(!blend->m_pkSingleInterpolator && !blend->m_ucInterpCount && pose->GetRefCount() == 1);
    }
}

void CheckIndexedPose()
{
    NiFloatsExtraDataController controller{};
    auto* values = new NiFloatsExtraData{};
    controller.m_spExtraData = values;
    values->m_uiSize = 2;
    values->m_pfValue = static_cast<float*>(FnvMemory::Allocate(2 * sizeof(float)));
    assert(values->m_pfValue);
    values->m_pfValue[0] = 3.25f;
    values->m_pfValue[1] = -9.f;
    NiInterpController& dispatch = controller;
    auto** slots = *reinterpret_cast<void***>(&dispatch);
    using Create = NiInterpolator* (__thiscall*)(NiInterpController*, unsigned short);
    using Sync = void (__thiscall*)(NiInterpController*, NiInterpolator*, unsigned short);
    auto create = reinterpret_cast<Create>(slots[53]);
    auto sync = reinterpret_cast<Sync>(slots[54]);
    // The extra-data index selects the source, not the slot's channel argument.
    controller.m_iFloatsExtraDataIndex = 1;
    NiPointer<NiInterpolator> pose(create(&dispatch, 0));
    assert(pose && pose->GetRTTI() == &NiFloatInterpolator::ms_RTTI && pose->GetRefCount() == 1);
    auto* scalar = static_cast<NiFloatInterpolator*>(pose.m_pObject);
    float result = 0.f;
    assert(!scalar->m_spFloatData && !scalar->m_uiLastIdx && pose->UpdateFloat(6.f, nullptr, result) && result == -9.f);
    CheckIndexedBlend(dispatch, pose.m_pObject);
    NiPointer<NiFloatData> previous(new NiFloatData);
    scalar->m_spFloatData = previous.m_pObject;
    scalar->m_uiLastIdx = 13;
    assert(previous->GetRefCount() == 2);
    controller.m_iFloatsExtraDataIndex = 0;
    sync(&dispatch, scalar, 1);
    assert(previous->GetRefCount() == 1 && !scalar->m_spFloatData);
    assert(scalar->m_uiLastIdx == 13 && scalar->m_fLastTime == 6.f);
    assert(pose->UpdateFloat(6.f, nullptr, result) && result == 3.25f);
    for (int index : {2, -1}) {
        controller.m_iFloatsExtraDataIndex = index;
        NiPointer<NiInterpolator> zero(dispatch.GetInterpolatorAtIndex(1));
        assert(zero && zero->UpdateFloat(7.f, nullptr, result) && result == 0.f);
        scalar->SetFloatValue(5.f);
        dispatch.SetInterpolatorForTarget(scalar, 0);
        assert(pose->UpdateFloat(7.f, nullptr, result) && result == 0.f);
    }
    assert(!controller.m_spInterpolator && values->GetRefCount() == 1 && pose->GetRefCount() == 1);
}

void CheckExtraControllerStreams()
{
    CheckIndexedPose();
    CheckColorBlend();
    CheckPoint3Blend();
    constexpr ControllerRecord records[] = {
        {0x05000005, 0x004d, -1}, {0x0a010067, 0x015d, -1},
        {0x0a010068, 0x017d, 2}, {0x0a01006c, 0x015d, 0},
        {0x0a01006d, 0x017d, -1}, {0x0a010072, 0x017d, -1},
        {0x14010000, 0x017d, -1}, {0x14010001, 0x017d, -1},
    };
    for (auto record : records) {
        CheckColorController(record);
        CheckIndexedController<NiFloatsExtraDataController>(record, record.version < 0x0a010068);
        CheckIndexedController<NiFloatsExtraDataPoint3Controller>(record, false);
    }
    std::puts("Win32 named controllers: manager flags, pose slots 53/54, float, RGBA and XYZ blend slots 55/57, names, indices and color links passed");
}
}
