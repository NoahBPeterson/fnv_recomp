// gamebryo2.2/corelibs/nianimation/nibsplinedata.cpp: NiBSplineData (7 functions)

#include "../../../../include/NiBSplineBasisData.h"
#include "../../../../include/NiBSplineData.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"
#include "nibsplinedata_decls.h"

// Preserve the per-transfer component size temporary used by the stream callbacks.
inline unsigned int* ComponentSize(const unsigned int& size)
{
    return const_cast<unsigned int*>(&size);
}

// Reads the control point count and compact control point count from the stream, allocating and reading the corresponding float and short arrays.
// @fnv 0x00a52870
// pdb: NiBSplineData::LoadBinary | NiBSplineData.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBSplineData::LoadBinary(NiStream& kStream)
{
    NiObject::LoadBinary(kStream);

    NiBinaryStream* pStream = kStream.m_pkIstr;
    unsigned int* puiControlPointCount = &m_uiControlPointCount;
    pStream->m_uiAbsoluteCurrentPos += pStream->m_pfnRead(pStream, puiControlPointCount, 4, ComponentSize(4), 1);
    if (*puiControlPointCount)
    {
        float* pfControlPoints = (float*)_NiMalloc_00aa1070(*puiControlPointCount * 4);
        unsigned int controlPointBytes = *puiControlPointCount * 4;
        m_pafControlPoints = pfControlPoints;
        pStream = kStream.m_pkIstr;
        pStream->m_uiAbsoluteCurrentPos += pStream->m_pfnRead(
            pStream, pfControlPoints, controlPointBytes, ComponentSize(4), 1);
    }

    pStream = kStream.m_pkIstr;
    puiControlPointCount = &m_uiCompactControlPointCount;
    pStream->m_uiAbsoluteCurrentPos += pStream->m_pfnRead(pStream, puiControlPointCount, 4, ComponentSize(4), 1);
    if (*puiControlPointCount)
    {
        short* psCompactControlPoints = (short*)_NiMalloc_00aa1070(*puiControlPointCount * 2);
        unsigned int compactControlPointBytes = *puiControlPointCount * 2;
        m_pasCompactControlPoints = psCompactControlPoints;
        pStream = kStream.m_pkIstr;
        pStream->m_uiAbsoluteCurrentPos += pStream->m_pfnRead(
            pStream, psCompactControlPoints, compactControlPointBytes, ComponentSize(2), 1);
    }
}

static void AccumulateSpline(const BSplineBasis<float, 3>& basis, const float* source,
                             unsigned dimension, float* value, int lastWeight)
{
    for (unsigned j = 0; j < dimension; ++j)
        value[j] = *source++ * basis.m_afWeights[0];
    for (int i = 1; i <= lastWeight; ++i)
        for (unsigned j = 0; j < dimension; ++j)
            value[j] += *source++ * basis.m_afWeights[i];
}

// Evaluate four compressed control points from the selected span.
// @fnv 0x00a526b0
// pdb: NiBSplineData::GetValueDegree3 | NiBSplineData.obj | retail, object-file run extension, low
// pdb params: fTime, afPos, uiDimension, pkBasisData, kControlPointHandle
// pdb locals: j, fBasisValue, iMax, iMin, kBasis, pfSource, iIndex, i
void NiBSplineData::CalculateSplineValue(float time, float* value, unsigned int dimension,
                                         NiBSplineBasisData* basisData, unsigned int handle, float offset,
                                         float halfRange)
{
    auto& basis = basisData->GetBSplineBasis();
    int first, last;
    basis.ComputeBasisWeights(time, first, last);
    float points[16];
    NiCompUtility_DecompressFloatArray(m_pasCompactControlPoints + dimension * first + handle,
                                       dimension * 4, offset, halfRange, points, dimension * 4);
    AccumulateSpline(basis, points, dimension, value, last - first);
}

void __cdecl _NiFree_00aa10f0(void*);

// @fnv 0x00a52510
NiBSplineData::~NiBSplineData()
{
    _NiFree_00aa10f0(m_pafControlPoints);
    _NiFree_00aa10f0(m_pasCompactControlPoints);
}

// @fnv 0x00a51e50
bool NiBSplineData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    // The PC compares the counts, not the samples in the two buffers.
    const auto* other = static_cast<const NiBSplineData*>(object);
    return m_uiControlPointCount == other->m_uiControlPointCount &&
           m_uiCompactControlPointCount == other->m_uiCompactControlPointCount;
}

template <class T> inline void WriteSplineValue(NiBinaryStream* stream, T* value)
{
    unsigned int size = sizeof(T);
    stream->m_uiAbsoluteCurrentPos += stream->m_pfnWrite(stream, value, sizeof(T), &size, 1);
}

inline void NiBinaryStream::BinaryWrite(const void* buffer, unsigned int totalBytes, unsigned int elementSize)
{
    unsigned int size = elementSize;
    m_uiAbsoluteCurrentPos += m_pfnWrite(this, buffer, totalBytes, &size, 1);
}

// Saves the base spline data, then writes the control point count and array, followed by the compact control points.
// @fnv 0x00a52950
// pdb: NiBSplineData::SaveBinary | NiBSplineData.obj | retail, object-file gap fill, high
// pdb params: kStream
void NiBSplineData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    WriteSplineValue(stream.m_pkOstr, &m_uiControlPointCount);
    if (m_uiControlPointCount)
        stream.m_pkOstr->BinaryWrite(m_pafControlPoints, m_uiControlPointCount * 4, 4);
    WriteSplineValue(stream.m_pkOstr, &m_uiCompactControlPointCount);
    if (m_uiCompactControlPointCount)
        stream.m_pkOstr->BinaryWrite(m_pasCompactControlPoints, m_uiCompactControlPointCount * 2, 2);
}

// @fnv 0x00a52a20
void NiBSplineData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiControlPointCount", m_uiControlPointCount));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiCompactControlPointCount", m_uiCompactControlPointCount));
}

// Evaluates a B-spline at fTime by accumulating weighted control points into afPos using basis weights and uiDimension.
// @fnv 0x00a52550
void NiBSplineData::CalculateSplineValue(float time, float* value, unsigned int dimension,
                                         NiBSplineBasisData* basisData, unsigned int handle)
{
    auto& basis = basisData->GetBSplineBasis();
    int first, last;
    basis.ComputeBasisWeights(time, first, last);
    AccumulateSpline(basis, m_pafControlPoints + handle + first * dimension,
                     dimension, value, last - first);
}
