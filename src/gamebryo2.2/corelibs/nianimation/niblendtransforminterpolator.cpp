#include "../../../../include/NiTArray.h"
// gamebryo2.2/corelibs/nianimation/niblendtransforminterpolator.cpp: NiBlendTransformInterpolator, BlendTransformInterpolator (9 functions)

#include "../../../../include/NiBlendTransformInterpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiQuatTransform.h"
#include "../../../../include/NiObjectNET.h"
#include "../../../../include/NiStream.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"

// @fnv 0x00a41110
// pdb: NiBlendTransformInterpolator::Update | NiBlendTransformInterpolator.obj | retail, upstream name already matches, high
// pdb params: fTime, pkInterpTarget, kValue
// pdb locals: bReturnValue
bool NiBlendTransformInterpolator::UpdateTransform(float fTime, NiObjectNET* pkInterpTarget, NiQuatTransform& kValue)
{
    bool bSuccess = false;
    if (m_ucInterpCount == 1)
        bSuccess = StoreSingleValue(fTime, pkInterpTarget, kValue);
    else if (m_ucInterpCount > 0)
    {
        NormalizeWeights();
        bSuccess = BlendValues(fTime, pkInterpTarget, kValue);
    }
    m_fLastTime = fTime;
    return bSuccess;
}

const NiRTTI NiBlendTransformInterpolator::ms_RTTI("NiBlendTransformInterpolator", &NiBlendInterpolator::ms_RTTI);

// @fnv 0x00a40a40
const NiRTTI* NiBlendTransformInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a40a20
// src: XBOX_PDB 0x00a40a20
// pdb: NiBlendTransformInterpolator::IsEqual | NiBlendTransformInterpolator.obj | retail, upstream name already matches, high
// pdb params: pkObject
bool NiBlendTransformInterpolator::IsEqual(NiObject* object) const
{
    return NiBlendInterpolator::IsEqual(object);
}

// Shares the PC slot-57 check at 00A39100 with the accumulated and tread variants.
bool NiBlendTransformInterpolator::InterpolatorIsCorrectType(NiInterpolator* interpolator)
{
    return interpolator->IsTransformValueSupported();
}

class FUN_00a40980_base
{
  public:
    virtual ~FUN_00a40980_base();
    FUN_00a40980_base(int a, float b, int c);
    int m_i04;
};

class FUN_00a40980 : public FUN_00a40980_base
{
  public:
    FUN_00a40980(int a, float b, int c);
    virtual ~FUN_00a40980();
};

// Forwards the three constructor arguments to the base class constructor.
// @fnv 0x00a40980
// pdb: NiBlendTransformInterpolator::NiBlendTransformInterpolator | NiBlendTransformInterpolator.obj | retail, call graph, medium
// pdb note: debug build links it to NiBlendFloatInterpolator::`scalar deleting destructor'
// pdb params: bManagerControlled, fWeightThreshold, ucArraySize
FUN_00a40980::FUN_00a40980(int a, float b, int c) : FUN_00a40980_base(a, b, c)
{}

void* __cdecl Object_DispatchCommandFour(unsigned int size);

struct NiBlendObject_b9169
{
    virtual void Update();
    char m04[0x2c];
    NiBlendObject_b9169() throw();
};

struct NiBlendObjectDerived_b9169 : NiBlendObject_b9169
{
    virtual void Update();
    static void* operator new(unsigned int size) throw()
    {
        return Object_DispatchCommandFour(size);
    }
};

struct NiUpdateOwner_b9169
{
    void NiBlendInterpolator_CopyMembers(NiBlendObject_b9169* pkDest, int kCloning);
};

struct FUN_00a40a50_cls : NiUpdateOwner_b9169
{
    NiBlendObject_b9169* CreateBlendObject(int a1);
};

// @fnv 0x00a40a50
// pdb: NiBlendTransformInterpolator::CreateClone | NiBlendTransformInterpolator.obj | debug, object-file run extension, low
// pdb params: kCloning
// pdb locals: pkObject
NiBlendObject_b9169* FUN_00a40a50_cls::CreateBlendObject(int aiValue)
{
    NiBlendObject_b9169* p = new NiBlendObjectDerived_b9169();
    NiBlendInterpolator_CopyMembers(p, aiValue);
    return p;
}

// @fnv 0x00a40ab0
void NiBlendTransformInterpolator::LoadBinary(NiStream& stream)
{
    NiBlendInterpolator::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0a01006e)
    {
        NiQuatTransform legacy;
        legacy.LoadBinary(stream);
    }
}

template <class T, class TAlloc> inline unsigned int NiTArray<T, TAlloc>::SetAtGrow(unsigned int uiIndex, const T& element)
{
        if (uiIndex >= m_usMaxSize)
            SetSize(uiIndex + m_usGrowBy);
        SetAt(uiIndex, element);
        return uiIndex;
    }
template <class T, class TAlloc> inline unsigned int NiTArray<T, TAlloc>::Add(const T& element)
{
        return SetAtGrow(m_usSize, element);
    }
typedef NiTArray<const char*, NiTMallocInterface<const char*> > AGViewerStrings;
void __stdcall NiBlendInterpolator_GetViewerStrings(AGViewerStrings* pkStrings);

// @fnv 0x00a41170
// src: XBOX_PDB 0x00a41170
// pdb: NiBlendTransformInterpolator::GetViewerStrings | NiBlendTransformInterpolator.obj | retail, upstream name already matches, high
// pdb params: pkStrings
void __stdcall NiBlendTransformInterpolator_GetViewerStrings(AGViewerStrings* pkStrings)
{
    NiBlendInterpolator_GetViewerStrings(pkStrings);
    pkStrings->Add(NiViewerStrings_NiGetViewerString_Title(NiBlendTransformInterpolator::ms_RTTI.m_pcName));
}

// @fnv 0x00a40aa0
// src: XBOX_PDB 0x00a40aa0
// pdb: NiBlendTransformInterpolator::CreateCloneInPlace | NiBlendTransformInterpolator.obj | debug, upstream name already matches, high
// pdb params: pkClone, kCloning
void NiBlendTransformInterpolator::CreateCloneInPlace(NiBlendTransformInterpolator* dest, CloningProcess& process)
{
    NiBlendInterpolator::CopyMembers(dest, process);
}

// @fnv 0x00a40c10
bool NiBlendTransformInterpolator::BlendValues(float time, NiObjectNET* target, NiQuatTransform& output)
{
    float translationWeight = 1.0f, scaleWeight = 1.0f;
    float tx = 0.0f, ty = 0.0f, tz = 0.0f, scale = 0.0f;
    NiQuaternion rotation(0.0f, 0.0f, 0.0f, 0.0f);
    bool hasTranslation = false, hasRotation = false, hasScale = false;
    for (unsigned i = 0; i < m_ucArraySize; ++i)
    {
        const auto& item = m_pkInterpArray[i];
        auto* child = item.m_spControllerInterpolator.m_pObject;
        if (!child || !(item.m_fNormalizedWeight > 0.0f))
            continue;
        const float weight = item.m_fNormalizedWeight;
        const float sampleTime = (m_uFlags & 1) ? item.m_fLastEvaluationTime : time;
        NiQuatTransform value;
        if (sampleTime == INVALID_TIME || !child->UpdateTransform(sampleTime, target, value))
        {
            translationWeight -= weight;
            scaleWeight -= weight;
            continue;
        }
        if (value.m_kTranslate != INVALID_TIME)
        {
            hasTranslation = true;
            tx += weight * value.m_kTranslate;
            ty += weight * value.y;
            tz += weight * value.z;
        }
        else
            translationWeight -= weight;

        // The legacy names m_kRotate/qy/qz/qw are W/X/Y/Z. Only X marks invalid rotation.
        if (value.qy != INVALID_TIME)
        {
            const NiQuaternion sample(value.m_kRotate, value.qy, value.qz, value.qw);
            const float dot = rotation.m_fX * sample.m_fX + rotation.m_fW * sample.m_fW +
                              rotation.m_fY * sample.m_fY + rotation.m_fZ * sample.m_fZ;
            const NiQuaternion aligned = hasRotation && dot < 0.0f ? sample.Negate() : sample;
            rotation.m_fW += weight * aligned.m_fW;
            rotation.m_fX += weight * aligned.m_fX;
            rotation.m_fY += weight * aligned.m_fY;
            rotation.m_fZ += weight * aligned.m_fZ;
            hasRotation = true;
        }
        if (value.m_fScale != INVALID_TIME)
        {
            hasScale = true;
            scale += weight * value.m_fScale;
        }
        else
            scaleWeight -= weight;
    }

    output.m_kTranslate = output.qy = output.m_fScale = INVALID_TIME;
    if (hasTranslation && translationWeight != 0.0f)
    {
        const float inverse = 1.0f / translationWeight;
        output.m_kTranslate = tx * inverse;
        output.y = ty * inverse;
        output.z = tz * inverse;
    }
    if (hasRotation)
    {
        rotation.MakeUnitLength();
        output.m_kRotate = rotation.m_fW;
        output.qy = rotation.m_fX;
        output.qz = rotation.m_fY;
        output.qw = rotation.m_fZ;
    }
    if (hasScale && !(scaleWeight < 0.0001))
        output.m_fScale = scale / scaleWeight;
    return !output.IsInvalid();
}
