#include "../../../../include/NiMatrix3.h"
#include "../../../../include/NiQuatTransform.h"
#include "../../../../include/NiTransform.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiStream.h"
#include "fnv_native_stream_bytes.h"
#include <float.h>

static constexpr float kInvalidTransformValue = -FLT_MAX;
extern "C" double __cdecl fabs(double);

// The PC stores validity in each channel's first tested float; setting a
// channel valid never invents a missing value. Quaternion X is at +0x10.
// @fnv 0x004942c0
bool NiQuatTransform::IsTranslateXNotNegatedConstant()
{
    return m_kTranslate != kInvalidTransformValue;
}

// @fnv 0x004963b0
void NiQuatTransform::SetTranslate(const NiPoint3& value)
{
    m_kTranslate = value.x;
    y = value.y;
    z = value.z;
    SetTranslateValid(true);
}

// @fnv 0x004963e0
void NiQuatTransform::SetRotate(const NiQuaternion& value)
{
    m_kRotate = value.m_fW;
    qy = value.m_fX;
    qz = value.m_fY;
    qw = value.m_fZ;
    SetRotateValid(true);
}

// @fnv 0x00496420
void NiQuatTransform::SetScale(float value)
{
    m_fScale = value;
    SetScaleValid(true);
}

// @fnv 0x00496440
void NiQuatTransform::SetTranslateValid(bool valid)
{
    if (!valid)
        m_kTranslate = kInvalidTransformValue;
}

// @fnv 0x00496470
void NiQuatTransform::SetRotateValid(bool valid)
{
    if (!valid)
        qy = kInvalidTransformValue;
}

// @fnv 0x004964a0
void NiQuatTransform::SetScaleValid(bool valid)
{
    if (!valid)
        m_fScale = kInvalidTransformValue;
}

// The PC blend controllers write only valid channels; local scale uses the
// absolute value even though the animation sample itself can be negative.
void NiQuatTransform::ApplyTo(NiTransform& local) const
{
    if (m_kTranslate != kInvalidTransformValue)
    {
        local.m_Translate.x = m_kTranslate;
        local.m_Translate.y = y;
        local.m_Translate.z = z;
    }
    if (qy != kInvalidTransformValue)
    {
        NiQuaternion rotation(m_kRotate, qy, qz, qw);
        rotation.ToRotationMatrix(local.m_Rotate);
    }
    if (m_fScale != kInvalidTransformValue)
        local.m_fScale = static_cast<float>(fabs(m_fScale));
}

// Reads translation, rotation and scale from the stream; for older versions reads validity bytes and sets invalid components to kInvalidTransformValue.
// @fnv 0x00a38bb0
// pdb: NiQuatTransform::LoadBinary | NiQuatTransform.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: bValid
void NiQuatTransform::LoadBinary(NiStream& kStream)
{
    // The PC makes eight 4-byte transfers. Commit only after the complete
    // transform (including old-format validity bytes) has arrived.
    float values[8];
    for (float& value : values)
        FnvStartup::ReadStreamValue(kStream, value);
    if (kStream.m_uiNifFileVersion < 0x0A01006E)
    {
        unsigned char valid;
        FnvStartup::ReadStreamValue(kStream, valid);
        if (!valid) values[0] = kInvalidTransformValue;
        FnvStartup::ReadStreamValue(kStream, valid);
        if (!valid) values[4] = kInvalidTransformValue;
        FnvStartup::ReadStreamValue(kStream, valid);
        if (!valid) values[7] = kInvalidTransformValue;
    }
    m_kTranslate = values[0];
    y = values[1];
    z = values[2];
    m_kRotate = values[3];
    qy = values[4];
    qz = values[5];
    qw = values[6];
    m_fScale = values[7];
}

struct Inner_00a6db50
{
    void __thiscall Set(float, float, float, float);
};
struct Outer_00a2bdb0
{
    int _0;
    Inner_00a6db50 _4;
    Outer_00a2bdb0* __thiscall ClearInnerVector();
};
// Calls the inner object's method with four zero floats and returns this.
// @fnv 0x00a2bdb0
// src: GUESS 0x00a2bdb0 (confidence: medium)
// pdb: NiTCBRotKey::NiTCBRotKey | NiTCBRotKey.obj | debug, object-file run extension, low
Outer_00a2bdb0* __thiscall Outer_00a2bdb0::ClearInnerVector()
{
    _4.Set(0.0f, 0.0f, 0.0f, 0.0f);
    return this;
}

// PC +0x10 is rotation X (qy in the recovered layout), not the scalar at +0x0C.
// Both compositions require two valid inputs for each output channel.
static NiQuatTransform ComposeTransforms(const NiQuatTransform& left, const NiQuatTransform& right, bool hierarchical)
{
    NiQuatTransform result;
    float scale = 1.0f;
    if (left.m_fScale != kInvalidTransformValue && right.m_fScale != kInvalidTransformValue)
    {
        scale = left.m_fScale * right.m_fScale;
        result.m_fScale = scale;
    }

    NiMatrix3 rotation = NiMatrix3::IDENTITY;
    if (left.qy != kInvalidTransformValue && right.qy != kInvalidTransformValue)
    {
        NiQuaternion lhs(left.m_kRotate, left.qy, left.qz, left.qw);
        NiQuaternion product = lhs * NiQuaternion(right.m_kRotate, right.qy, right.qz, right.qw);
        product.MakeUnitLength();
        result.m_kRotate = product.m_fW;
        result.qy = product.m_fX;
        result.qz = product.m_fY;
        result.qw = product.m_fZ;
        if (hierarchical)
            lhs.ToRotationMatrix(rotation);
    }

    if (left.m_kTranslate != kInvalidTransformValue && right.m_kTranslate != kInvalidTransformValue)
    {
        if (hierarchical)
        {
            // A38830 applies the raw left rotation and the product of both scales.
            const NiPoint3 point = rotation * NiPoint3(right.m_kTranslate, right.y, right.z);
            result.m_kTranslate = left.m_kTranslate + scale * point.x;
            result.y = left.y + scale * point.y;
            result.z = left.z + scale * point.z;
        }
        else
        {
            result.m_kTranslate = right.m_kTranslate + left.m_kTranslate;
            result.y = right.y + left.y;
            result.z = right.z + left.z;
        }
    }
    return result;
}

// @fnv 0x00a38a00
NiQuatTransform NiQuatTransform::operator*(const NiQuatTransform& other) const
{
    return ComposeTransforms(*this, other, false);
}

// @fnv 0x00a38830
NiQuatTransform NiQuatTransform::HierApply(const NiQuatTransform& other) const
{
    return ComposeTransforms(*this, other, true);
}

// @fnv 0x00a38cb0
void NiQuatTransform::GetViewerStrings(NiViewerStringsArray* strings)
{
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title("NiQuatTransform"));
    if (m_kTranslate != -FLT_MAX)
    {
        NiPoint3 point;
        point.x = m_kTranslate;
        point.y = y;
        point.z = z;
        AppendViewerString(*strings, point.GetViewerString_00a59af0("m_kTranslate"));
    }
    if (qy != -FLT_MAX)
    {
        NiQuaternion rotation(m_kRotate, qy, qz, qw);
        char label[] = "m_kRotate";
        AppendViewerString(*strings, rotation.GetViewerString(label));
    }
    if (m_fScale != -FLT_MAX)
        AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fScale", m_fScale));
}

// PC 0x00a38b60 saves the point, the snapped quaternion, then scale.
// @fnv 0x00a38b60
// pdb: NiQuatTransform::SaveBinary | NiQuatTransform.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiQuatTransform::SaveBinary(NiStream* kStream)
{
    FnvStartup::WriteStreamValue(*kStream, m_kTranslate);
    FnvStartup::WriteStreamValue(*kStream, y);
    FnvStartup::WriteStreamValue(*kStream, z);
    NiQuaternion rotation(m_kRotate, qy, qz, qw);
    rotation.SaveBinary(kStream);
    m_kRotate = rotation.m_fW;
    qy = rotation.m_fX;
    qz = rotation.m_fY;
    qw = rotation.m_fZ;
    FnvStartup::WriteStreamValue(*kStream, m_fScale);
}

// Multiplies this quaternion by q using the Hamilton product and returns the resulting quaternion.
// @fnv 0x00a2bcf0
// src: GUESS 0x00a2bcf0 (confidence: medium)
// pdb: NiQuaternion::operator* | NiTCBRotKey.obj | retail, call graph, high
// pdb params: c
NiQuaternion NiQuaternion::operator*(const NiQuaternion& q) const
{
    return NiQuaternion(
        m_fW * q.m_fW - m_fX * q.m_fX - m_fY * q.m_fY - m_fZ * q.m_fZ,
        m_fW * q.m_fX + m_fX * q.m_fW + m_fY * q.m_fZ - m_fZ * q.m_fY,
        m_fW * q.m_fY + m_fY * q.m_fW + m_fZ * q.m_fX - m_fX * q.m_fZ,
        m_fW * q.m_fZ + m_fZ * q.m_fW + m_fX * q.m_fY - m_fY * q.m_fX);
}

// Inverse writes into an existing transform. Invalid channels change only
// the marker component, leaving the other destination floats untouched.
static void InvertTransform(const NiQuatTransform& source, NiQuatTransform& dest, bool hierarchical)
{
    float scale = 1.0f;
    if (source.m_fScale == kInvalidTransformValue)
        dest.m_fScale = kInvalidTransformValue;
    else
    {
        scale = 1.0f / source.m_fScale;
        dest.m_fScale = scale;
    }

    NiMatrix3 rotation = NiMatrix3::IDENTITY;
    if (source.qy == kInvalidTransformValue)
        dest.qy = kInvalidTransformValue;
    else
    {
        NiQuaternion inverse = NiQuaternion::UnitInverse(
            NiQuaternion(source.m_kRotate, source.qy, source.qz, source.qw));
        dest.m_kRotate = inverse.m_fW;
        dest.qy = inverse.m_fX;
        dest.qz = inverse.m_fY;
        dest.qw = inverse.m_fZ;
        if (hierarchical)
            inverse.ToRotationMatrix(rotation);
    }

    if (source.m_kTranslate == kInvalidTransformValue)
        dest.m_kTranslate = kInvalidTransformValue;
    else if (hierarchical)
    {
        const NiPoint3 point = rotation * NiPoint3(-source.m_kTranslate, -source.y, -source.z);
        dest.m_kTranslate = point.x * scale;
        dest.y = point.y * scale;
        dest.z = point.z * scale;
    }
    else
    {
        dest.m_kTranslate = -source.m_kTranslate;
        dest.y = -source.y;
        dest.z = -source.z;
    }
}

// @fnv 0x00a385d0
void NiQuatTransform::Invert(NiQuatTransform& dest) const
{
    InvertTransform(*this, dest, false);
}

// @fnv 0x00a386a0
void NiQuatTransform::HierInvert(NiQuatTransform& dest) const
{
    InvertTransform(*this, dest, true);
}
