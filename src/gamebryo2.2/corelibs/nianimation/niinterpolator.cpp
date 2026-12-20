#include "../../../../include/NiInterpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiColorA.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiQuaternion.h"
#include <float.h>

// These are data in the PC image, not values set during scene startup.
constexpr NiPoint3 NiInterpolator::INVALID_POINT3(NiPoint3::Splat{}, -FLT_MAX);
constexpr NiColorA NiInterpolator::INVALID_COLOR(NiColorA::Splat{}, -FLT_MAX);
const unsigned char NiInterpolator::INVALID_BOOL = 2;
const float NiInterpolator::INVALID_FLOAT = -FLT_MAX;
constexpr NiQuaternion NiInterpolator::INVALID_QUATERNION(NiQuaternion::Splat{}, -FLT_MAX);

// PC A88A40 delegates to the object stream (including old-version group IDs).
void NiInterpolator::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
}

const NiRTTI NiInterpolator::ms_RTTI("NiInterpolator", &NiObject::ms_RTTI);

// @fnv 0x00a56ff0
NiInterpolator::NiInterpolator() : m_fLastTime(-FLT_MAX)
{
}

// @fnv 0x00a57010
// The compiler supplies the deleting destructor at A57080 via NiMemObject.
NiInterpolator::~NiInterpolator() = default;

// @fnv 0x00a57070
const NiRTTI* NiInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a570b0
void NiInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// PC 0109A924 slots 35-40 all point to 00A57020 (false, ret 12).
// Unsupported updates leave both the output and the cached time alone.
// @fnv 0x00a57020
bool NiInterpolator::UpdateTransform(float, NiObjectNET*, NiQuatTransform&)
{
    return false;
}

bool NiInterpolator::UpdateColorA(float, NiObjectNET*, NiColorA&)
{
    return false;
}

bool NiInterpolator::UpdatePoint3(float, NiObjectNET*, NiPoint3&)
{
    return false;
}

bool NiInterpolator::UpdateQuaternion(float, NiObjectNET*, NiQuaternion&)
{
    return false;
}

bool NiInterpolator::UpdateFloat(float, NiObjectNET*, float&)
{
    return false;
}

bool NiInterpolator::UpdateBool(float, NiObjectNET*, bool&)
{
    return false;
}

// Slots 41-46 return false even though derived interpolators can handle specific channels.
bool NiInterpolator::IsBoolValueSupported() const
{
    return false;
}

bool NiInterpolator::IsFloatValueSupported() const
{
    return false;
}

bool NiInterpolator::IsQuaternionValueSupported() const
{
    return false;
}

bool NiInterpolator::IsPoint3ValueSupported() const
{
    return false;
}

bool NiInterpolator::IsColorAValueSupported() const
{
    return false;
}

bool NiInterpolator::IsTransformValueSupported() const
{
    return false;
}

// A29680 and D070A0: there is no key data on the base class.
void NiInterpolator::Collapse()
{
}

void NiInterpolator::SetActiveTimeRange(float, float)
{
}

// @fnv 0x00a57030
void NiInterpolator::GetInterpolatorTimeRange(float& begin, float& end) const
{
    begin = 0.0f;
    end = 0.0f;
}

// @fnv 0x00a57050
NiInterpolator* NiInterpolator::CloneForTimeRange(float, float)
{
    auto* copy = static_cast<NiInterpolator*>(NiObject::Clone());
    copy->SetUpDependencies();
    return copy;
}

// Slots 51/52 have distinct ABIs (AA09D0 ret 4, B606E0 ret 0).
bool NiInterpolator::ResolveTargetObject(NiAVObjectPalette*)
{
    return true;
}

bool NiInterpolator::SetUpDependencies()
{
    return true;
}

bool NiInterpolator::AlwaysUpdate() const
{
    return false;
}

NiBoolInterpolator* NiInterpolator::IsNiBoolInterpolator() const
{
    return nullptr;
}
