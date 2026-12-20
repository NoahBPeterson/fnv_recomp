#include "../../../../include/NiStream.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiAccumItem.h"
#include <float.h>
#include <memory>
#include "../../../../include/NiBlendAccumTransformInterpolator.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "../../../../include/NiQuatTransform.h"
#include <string.h>
#include <math.h>

// Preserve the original inline value copies and invalid-component tests.
inline NiQuaternion& NiQuaternion::operator=(const NiQuaternion& other)
{
    memcpy(this, &other, sizeof(*this));
    return *this;
}
inline bool NiQuatTransform::IsMarkedInvalid() const
{
    return m_fScale == -3.4028234663852886e38 && qy == -3.4028234663852886e38 && m_kTranslate == -3.4028234663852886e38;
}
inline bool NiQuatTransform::IsMarkedInvalid()
{
    return static_cast<const NiQuatTransform&>(*this).IsMarkedInvalid();
}
void AccumItem::ResetRotation()
{
    for (unsigned row = 0; row < 3; ++row)
        for (unsigned column = 0; column < 3; ++column)
            rotation.m_pEntry[row][column] = (row == column) ? 1.0f : 0.0f;
}

// @fnv 0x00a362f0
// NiQuatTransform's default constructor marks every component invalid.
AccumItem::AccumItem() noexcept : time(-FLT_MAX)
{
    ResetRotation();
}
// @fnv 0x00a397b0
// src: XBOX_RETAIL_PDB 0x00a397b0
// pdb: NiBlendAccumTransformInterpolator::StoreSingleValue | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: fTime, pkInterpTarget, kValue
// pdb locals: kLastInv
bool NiBlendAccumTransformInterpolator::StoreSingleValue(float fTime, NiObjectNET* pkInterpTarget,
                                                                   NiQuatTransform& kValue)
{
    if (m_uFlags & 1)
        fTime = m_fSingleTime;
    if (fTime == NiBlendInterpolator::INVALID_TIME)
        return false;
    CalculateSingleValue(fTime, pkInterpTarget);
    if (m_bReset || m_kAccumulatedTransformValue.IsMarkedInvalid())
    {
        NiQuatTransform inverse;
        m_pkAccumArray[m_ucSingleIdx].value.TransformBy(inverse);
        if (m_kAccumulatedTransformValue.IsMarkedInvalid())
            m_kAccumulatedTransformValue = inverse;
        else
            m_kAccumulatedTransformValue = m_kAccumulatedTransformValue.CombineTransforms(inverse);
        m_bReset = false;
    }
    if (m_kAccumulatedTransformValue.IsMarkedInvalid())
        return false;
    kValue = m_kAccumulatedTransformValue.CombineTransforms(m_pkAccumArray[m_ucSingleIdx].value);
    return true;
}

// @fnv 0x00a391c0
// A92660 tests all four quaternion components, not sign-equivalent rotations.
bool NiQuatTransform::operator==(const NiQuatTransform& other) const
{
    return m_kTranslate == other.m_kTranslate && y == other.y && z == other.z &&
           m_kRotate == other.m_kRotate && qy == other.qy && qz == other.qz && qw == other.qw &&
           m_fScale == other.m_fScale;
}

// @fnv 0x00fb4bb0
const NiRTTI NiBlendAccumTransformInterpolator::ms_RTTI("NiBlendAccumTransformInterpolator", &NiBlendInterpolator::ms_RTTI);

// @fnv 0x00a36480
const NiRTTI* NiBlendAccumTransformInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a39230
NiBlendAccumTransformInterpolator::NiBlendAccumTransformInterpolator()
    : NiBlendAccumTransformInterpolator(false, 0.0f, 0)
{}

// @fnv 0x00a363b0
NiBlendAccumTransformInterpolator::NiBlendAccumTransformInterpolator(bool managerControlled,
    float threshold, unsigned char arraySize)
    : NiBlendInterpolator(managerControlled, threshold, arraySize),
      m_pkAccumArray(arraySize ? new AccumItem[arraySize] : nullptr), m_bReset(false)
{}

// @fnv 0x00a39290
NiBlendAccumTransformInterpolator::~NiBlendAccumTransformInterpolator()
{
    delete[] m_pkAccumArray;
}

// @fnv 0x00a394b0
// pdb: NiBlendAccumTransformInterpolator::GetValue | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: kValue
bool NiBlendAccumTransformInterpolator::vf59(NiQuatTransform* kValue)
{
    const NiQuatTransform* pAcc = &m_kAccumulatedTransformValue;
    if (pAcc->IsMarkedInvalid())
        return false;
    if (m_ucInterpCount == 1)
    {
        *kValue = m_kAccumulatedTransformValue.CombineTransforms(m_pkAccumArray[m_ucSingleIdx].value);
        return true;
    }
    *kValue = *pAcc;
    return true;
}

// @fnv 0x00a39700
NiObject* __cdecl NiBlendAccumTransformInterpolator::CreateObject()
{
    return new NiBlendAccumTransformInterpolator;
}

// @fnv 0x00a39720
// pdb: NiBlendAccumTransformInterpolator::SaveBinary | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: kStream
// pdb locals: uc
void NiBlendAccumTransformInterpolator::SaveBinary(NiStream& stream)
{
    NiBlendInterpolator::SaveBinary(stream);
    for (unsigned i = 0; i < m_ucArraySize; ++i)
    {
        AccumItem& item = m_pkAccumArray[i];
        item.value.SaveBinary(&stream);
        item.accum.SaveBinary(&stream);
        item.rotation.SaveBinary(stream);
    }
    m_kAccumulatedTransformValue.SaveBinary(&stream);
}

// @fnv 0x00a39780
// pdb: NiBlendAccumTransformInterpolator::IsEqual | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: pkObject
// pdb locals: pkDest
bool NiBlendAccumTransformInterpolator::IsEqual(NiObject* pkObject) const
{
    if (!NiBlendInterpolator::IsEqual(pkObject))
        return false;
    return m_kAccumulatedTransformValue ==
           static_cast<NiBlendAccumTransformInterpolator*>(pkObject)->m_kAccumulatedTransformValue;
}

// @fnv 0x00a39ec0
// pdb: NiBlendAccumTransformInterpolator::ReallocateArrays | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb locals: ucOldArraySize, bReturn, pkNewAccumArray, uc
bool NiBlendAccumTransformInterpolator::GrowInterpolatorArray()
{
    unsigned char ucOldCount = m_ucArraySize;
    bool bResized = NiBlendInterpolator::GrowInterpolatorArray();
    if (bResized)
    {
        AccumItem* pkNewAccumArray = new AccumItem[m_ucArraySize];
        for (unsigned char uc = 0; uc < ucOldCount; uc++)
            pkNewAccumArray[uc] = m_pkAccumArray[uc];
        delete[] m_pkAccumArray;
        m_pkAccumArray = pkNewAccumArray;
    }
    return bResized;
}

// @fnv 0x00a3a450
// src: XBOX_RETAIL_PDB 0x00a3a450
// pdb: NiBlendAccumTransformInterpolator::CopyMembers | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: pkDest, kCloning
// pdb locals: uc
void NiBlendAccumTransformInterpolator::CopyMembers(NiBlendAccumTransformInterpolator* dest, CloningProcess& process)
{
    NiBlendInterpolator::CopyMembers(dest, process);
    // Unlike streaming, cloning includes each slot's time. The reset byte stays at its constructor default.
    dest->m_pkAccumArray = new AccumItem[m_ucArraySize];
    for (unsigned char i = 0; i < m_ucArraySize; i++)
        dest->m_pkAccumArray[i] = m_pkAccumArray[i];
    dest->m_kAccumulatedTransformValue = m_kAccumulatedTransformValue;
}

// @fnv 0x00a3a4f0
// pdb: NiBlendAccumTransformInterpolator::LoadBinary | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: kStream
// pdb locals: uc
void NiBlendAccumTransformInterpolator::LoadBinary(NiStream& stream)
{
    NiBlendInterpolator::LoadBinary(stream);
    std::unique_ptr<AccumItem[]> items(new AccumItem[m_ucArraySize]);
    for (unsigned i = 0; i < m_ucArraySize; ++i)
    {
        items[i].value.LoadBinary(stream);
        items[i].accum.LoadBinary(stream);
        items[i].rotation.LoadBinary(stream);
    }
    NiQuatTransform accumulated;
    accumulated.LoadBinary(stream);
    delete[] m_pkAccumArray;
    m_pkAccumArray = items.release();
    m_kAccumulatedTransformValue = accumulated;
}

void __fastcall NiBlendAccumTransformInterpolator_CalculateValue(NiBlendAccumTransformInterpolator*, int, unsigned char, float, NiObjectNET*);
bool __fastcall NiBlendAccumTransformInterpolator_BlendValues(NiBlendAccumTransformInterpolator*, int, float, NiObjectNET*, NiQuatTransform&);

// @fnv 0x00a3a580
// pdb: NiBlendAccumTransformInterpolator::Update | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: fTime, pkInterpTarget, kValue
// pdb locals: bReturnValue, uc, fUpdateTime
bool NiBlendAccumTransformInterpolator::UpdateTransform(float time, NiObjectNET* target, NiQuatTransform& value)
{
    bool result = false;
    if (m_ucInterpCount == 1)
        result = StoreSingleValue(time, target, value);
    else if (m_ucInterpCount > 0)
    {
        NormalizeWeights();
        for (unsigned char i = 0; i < m_ucArraySize; ++i)
        {
            const auto& item = m_pkInterpArray[i];
            if (!item.m_spControllerInterpolator.m_pObject || item.m_fNormalizedWeight == 0.0f)
                continue;
            const float updateTime = (m_uFlags & 1) ? item.m_fLastEvaluationTime : time;
            if (updateTime != NiBlendInterpolator::INVALID_TIME)
                NiBlendAccumTransformInterpolator_CalculateValue(this, 0, i, updateTime, target);
        }
        result = NiBlendAccumTransformInterpolator_BlendValues(this, 0, time, target, value);
    }
    m_fLastTime = time;
    return result;
}

// @fnv 0x00a3a660
// pdb: NiBlendAccumTransformInterpolator::CreateClone | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: kCloning
// pdb locals: pkObject
NiObject* NiBlendAccumTransformInterpolator::MakeClone(CloningProcess& process)
{
    auto* result = new NiBlendAccumTransformInterpolator;
    CopyMembers(result, process);
    return result;
}

// @fnv 0x00a3a6b0
void NiBlendAccumTransformInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiBlendInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    m_kAccumulatedTransformValue.GetViewerStrings(strings);
}

void _fnv_CopyFilePath(char*, unsigned int, const char*, unsigned int);
// Copies a file path from the source buffer into the destination buffer using the given sizes and returns the destination pointer.
// @fnv 0x00a574b0
char* CopyFilePath(char* pcDestination, unsigned int uiDestinationSize, const char* pcSource, unsigned int uiSourceSize)
{
    _fnv_CopyFilePath(pcDestination, uiDestinationSize, pcSource, uiSourceSize);
    return pcDestination;
}

// Updates the interpolator at the current index with the given time and object, accumulating a cycle transform when time moves backwards.
// @fnv 0x00a39530
// src: XBOX_RETAIL_PDB 0x00a39530
// pdb: NiBlendAccumTransformInterpolator::CalculateSingleValue | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: fTime, pkInterpTarget
// pdb locals: kAccumItem, pkInterpolator, bSuccess, fEndTime, kInvBegin, kBeginTransform, fBeginTime, kEndTransform
void NiBlendAccumTransformInterpolator::CalculateSingleValue(float fTime, NiObjectNET* pkInterpTarget)
{
    NiInterpolator* interp = m_pkInterpArray[m_ucSingleIdx].m_spControllerInterpolator.m_pObject;
    AccumItem& item = m_pkAccumArray[m_ucSingleIdx];
    if (item.time != fTime)
    {
        if (item.time > fTime)
        {
            NiQuatTransform& cycle = item.accum;
            if (cycle.IsMarkedInvalid())
            {
                float begin, end;
                interp->GetInterpolatorTimeRange(begin, end);
                NiQuatTransform first;
                interp->UpdateTransform(begin, pkInterpTarget, first);
                NiQuatTransform last;
                interp->UpdateTransform(end, pkInterpTarget, last);
                NiQuatTransform inverse;
                first.TransformBy(inverse);
                cycle = last.CombineTransforms(inverse);
            }
            if (!m_kAccumulatedTransformValue.IsMarkedInvalid())
                m_kAccumulatedTransformValue = m_kAccumulatedTransformValue.CombineTransforms(cycle);
        }
        interp->UpdateTransform(fTime, pkInterpTarget, item.value);
    }
    item.time = fTime;
}

__forceinline void InvalidateAccumulatedValue(AccumItem& item)
{
    item.accum.m_fScale = item.accum.qy = item.accum.m_kTranslate = item.value.m_fScale =
        item.value.qy = item.value.m_kTranslate = item.time = -3.4028234663852886e38f;
    item.ResetRotation();
}

// Invalidates the selected slot and, with two interpolators, may combine and invalidate the old slot.
// @fnv 0x00a392b0
// pdb: NiBlendAccumTransformInterpolator::AddInterpInfo | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: pkInterpolator, fWeight, cPriority, fEaseSpinner
// pdb locals: ucSingleIdx, ucIndex
unsigned char NiBlendAccumTransformInterpolator::AddInterpolatorItem(NiInterpolator* interpolator,
    float weight, char priority, float ease)
{
    unsigned char oldIndex = m_ucSingleIdx;
    unsigned char newIndex = NiBlendInterpolator::AddInterpolatorItem(interpolator, weight, priority, ease);
    if (newIndex != 0xff)
    {
        InvalidateAccumulatedValue(m_pkAccumArray[newIndex]);
        if (m_ucInterpCount == 1)
        {
            m_bReset = true;
        }
        else if (m_ucInterpCount == 2)
        {
            if (!m_kAccumulatedTransformValue.IsMarkedInvalid() && !m_pkAccumArray[oldIndex].value.IsMarkedInvalid())
            {
                m_kAccumulatedTransformValue =
                    m_kAccumulatedTransformValue.CombineTransforms(m_pkAccumArray[oldIndex].value);
            }
            InvalidateAccumulatedValue(m_pkAccumArray[oldIndex]);
        }
    }
    return newIndex;
}

static NiQuaternion TransformRotation(const NiQuatTransform& value)
{
    return NiQuaternion(value.m_kRotate, value.qy, value.qz, value.qw);
}

static void SetRotation(NiQuatTransform& value, const NiQuaternion& rotation)
{
    value.m_kRotate = rotation.m_fW;
    value.qy = rotation.m_fX;
    value.qz = rotation.m_fY;
    value.qw = rotation.m_fZ;
}

static void SetReferenceRotation(const NiQuatTransform& accumulated, const NiQuatTransform& source, NiMatrix3& matrix)
{
    const NiQuaternion first = accumulated.qy != -3.4028234663852886e38
        ? TransformRotation(accumulated) : NiQuaternion::IDENTITY;
    const NiQuaternion second = source.qy != -3.4028234663852886e38
        ? NiQuaternion::UnitInverse(TransformRotation(source)) : NiQuaternion::IDENTITY;
    (first * second).ToRotationMatrix(matrix);
}
static void RotateTranslation(const NiMatrix3& rotation, NiQuatTransform& value)
{
    const NiPoint3 result = rotation * NiPoint3(value.m_kTranslate, value.y, value.z);
    value.m_kTranslate = result.x;
    value.y = result.y;
    value.z = result.z;
}
__forceinline void SetTransformTranslationAndRotation(NiQuatTransform& value)
{
    value.m_kTranslate = value.y = value.z = 0.0f;
    SetRotation(value, NiQuaternion::IDENTITY);
}
// Updates the indexed state from the interpolator at time, computing transform deltas and rotation data when needed.
// @fnv 0x00a39f60
// src: XBOX_RETAIL_PDB 0x00a39f60
// pdb: NiBlendAccumTransformInterpolator::CalculateValue | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: ucIndex, fTime, pkInterpTarget
// pdb locals: kAccumItem, pkInterpolator, bSuccess, kAccumRot, kInvLast, kRefFrame, fEndTime, kInvBegin, kBeginTransform, fBeginTime, kNowTransform, kEndTransform, kAccumRotate
void __fastcall NiBlendAccumTransformInterpolator_CalculateValue(NiBlendAccumTransformInterpolator* self, int,
                                       unsigned char index, float time, NiObjectNET* target)
{
    NiInterpolator* interpolator = self->m_pkInterpArray[index].m_spControllerInterpolator.m_pObject;
    AccumItem* state = self->m_pkAccumArray + index;
    if (!interpolator || state->time == time)
    {
        SetTransformTranslationAndRotation(state->accum);
        state->accum.m_fScale = 1.0f;
        state->time = time;
        return;
    }
    if (self->m_bReset || state->value.IsInvalid())
    {
        interpolator->UpdateTransform(time, target, state->value);
        SetReferenceRotation(self->m_kAccumulatedTransformValue, state->value, state->rotation);
    }
    if (time < state->time && !self->m_bReset)
    {
        float begin, end;
        interpolator->GetInterpolatorTimeRange(begin, end);
        NiQuatTransform last;
        interpolator->UpdateTransform(end, target, last);
        NiQuatTransform first;
        interpolator->UpdateTransform(begin, target, first);
        NiQuatTransform current;
        interpolator->UpdateTransform(time, target, current);
        NiQuatTransform inverse;
        state->value.Invert(&inverse);
        state->accum = inverse.CombineTransforms(static_cast<void*>(&last));
        if (state->accum.m_kTranslate != -3.4028234663852886e38)
            RotateTranslation(state->rotation, state->accum);
        SetReferenceRotation(self->m_kAccumulatedTransformValue, first, state->rotation);
        first.Invert(&inverse);
        state->value = inverse.CombineTransforms(static_cast<void*>(&current));
        if (state->value.m_kTranslate != -3.4028234663852886e38)
            RotateTranslation(state->rotation, state->value);
        state->accum = state->accum.CombineTransforms(static_cast<void*>(&state->value));
        state->value = current;
    }
    else
    {
        NiQuatTransform current;
        interpolator->UpdateTransform(time, target, current);
        NiQuatTransform inverse;
        state->value.Invert(&inverse);
        state->accum = inverse.CombineTransforms(static_cast<void*>(&current));
        if (state->accum.m_kTranslate != -3.4028234663852886e38)
            RotateTranslation(state->rotation, state->accum);
        state->value = current;
    }
    self->m_bReset = false;
    state->time = time;
}

struct PositionOps
{
    float x, y, z;
    PositionOps operator*(float f) const
    {
        PositionOps result;
        result.x = x * f;
        result.y = y * f;
        result.z = z * f;
        return result;
    }
    PositionOps& operator+=(const PositionOps& other)
    {
        x = x + other.x;
        y = y + other.y;
        z = z + other.z;
        return *this;
    }
};
// Combines available accumulated transform components, copies the result to output, and returns false if none are available or the result is invalid.
// @fnv 0x00a39960
// src: XBOX_RETAIL_PDB 0x00a39960
// pdb: NiBlendAccumTransformInterpolator::BlendValues | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: fTime, pkInterpTarget, kValue
// pdb locals: kFinalTranslate, bTransChanged, kFinalRotate, fFinalScale, fTotalScaleWeight, bAccumTransformInvalid, bRotChanged, bFirstRotation, bScaleChanged, fTotalTransWeight, uc, kAccumItem, kItem, kTransform, kRotValue, fCos, kFinalTransform
bool __fastcall NiBlendAccumTransformInterpolator_BlendValues(NiBlendAccumTransformInterpolator* self, int, float time,
                                      NiObjectNET* target, NiQuatTransform& output)
{
    float positionWeight = 1.0f;
    float current = 1.0f;
    NiQuaternion firstRotation(0.0f, 0.0f, 0.0f, 0.0f);
    PositionOps kAccumulatedPosition = {};
    bool rot = false;
    bool hasRotation = false;
    float z = 0.0f;
    bool item = false;
    bool j = self->m_kAccumulatedTransformValue.IsMarkedInvalid();
    if (j)
    {
        SetTransformTranslationAndRotation(self->m_kAccumulatedTransformValue);
        self->m_kAccumulatedTransformValue.m_fScale = 1.0f;
    }
    bool bFirstRotation = true;
    for (unsigned char i = 0; i < self->m_ucArraySize; ++i)
    {
        const auto& kInterpItem = self->m_pkInterpArray[i];
        AccumItem& b = self->m_pkAccumArray[i];
        if (!kInterpItem.m_spControllerInterpolator.m_pObject || !(kInterpItem.m_fNormalizedWeight > 0.00001f))
            continue;
        const NiQuatTransform& kSourceTransform = j ? b.value : b.accum;
        const float temp = kInterpItem.m_fNormalizedWeight;
        if (kSourceTransform.m_kTranslate != -3.4028234663852886e38)
        {
            rot = true;
            const PositionOps sourcePosition = {kSourceTransform.m_kTranslate, kSourceTransform.y, kSourceTransform.z};
            const PositionOps kWeightedPosition = sourcePosition * temp;
            kAccumulatedPosition.x = kAccumulatedPosition.x + kWeightedPosition.x;
            kAccumulatedPosition.y += kWeightedPosition.y;
            kAccumulatedPosition.z += kWeightedPosition.z;
        }
        else
        {
            positionWeight -= temp;
        }
        if (kSourceTransform.qy != -3.4028234663852886e38)
        {
            NiQuaternion kSourceRotation = TransformRotation(kSourceTransform);
            if (!bFirstRotation)
            {
                double x = kSourceRotation.m_fX * firstRotation.m_fX;
                float r = firstRotation.m_fW * kSourceRotation.m_fW + x + kSourceRotation.m_fY * firstRotation.m_fY +
                          kSourceRotation.m_fZ * firstRotation.m_fZ;
                if (r < 0.0f)
                    kSourceRotation = kSourceRotation.Negate();
            }
            else
            {
                bFirstRotation = false;
            }
            kSourceRotation = kSourceRotation.ScaleFourComponents(temp);
            firstRotation.m_fW = kSourceRotation.m_fW + firstRotation.m_fW;
            firstRotation.m_fX += kSourceRotation.m_fX;
            firstRotation.m_fY += kSourceRotation.m_fY;
            firstRotation.m_fZ += kSourceRotation.m_fZ;
            hasRotation = true;
        }
        if (kSourceTransform.m_fScale != -3.4028234663852886e38)
        {
            item = true;
            z += temp * kSourceTransform.m_fScale;
        }
        else
        {
            current -= temp;
        }
    }
    if (rot || hasRotation || item)
    {
        NiQuatTransform kIter;
        if (rot)
        {
            const float fInvPositionWeight = 1.0f / positionWeight;
            kAccumulatedPosition.x = fInvPositionWeight * kAccumulatedPosition.x;
            const double inv = fInvPositionWeight;
            kAccumulatedPosition.y = inv * kAccumulatedPosition.y;
            kAccumulatedPosition.z = inv * kAccumulatedPosition.z;
            kIter.m_kTranslate = kAccumulatedPosition.x;
            kIter.y = kAccumulatedPosition.y;
            kIter.z = kAccumulatedPosition.z;
        }
        if (hasRotation)
        {
            double scaleWeight = firstRotation.m_fX;
            float fRotationLength =
                (float)sqrt((float)(firstRotation.m_fW * firstRotation.m_fW + scaleWeight * scaleWeight +
                                    firstRotation.m_fY * firstRotation.m_fY + firstRotation.m_fZ * firstRotation.m_fZ));
            const float invW = (float)(1.0f / fRotationLength);
            firstRotation.m_fW = invW * firstRotation.m_fW;
            const double inv = invW;
            firstRotation.m_fX = inv * firstRotation.m_fX;
            firstRotation.m_fY = firstRotation.m_fY * inv;
            firstRotation.m_fZ = firstRotation.m_fZ * inv;
            SetRotation(kIter, firstRotation);
        }
        if (item)
        {
            if (current > 0.00001f)
                kIter.m_fScale = (1.0f / current) * z;
        }
        self->m_kAccumulatedTransformValue = self->m_kAccumulatedTransformValue.CombineTransforms(static_cast<void*>(&kIter));
        if (self->m_kAccumulatedTransformValue.IsMarkedInvalid())
            return false;
        output = self->m_kAccumulatedTransformValue;
        return true;
    }
    return false;
}
