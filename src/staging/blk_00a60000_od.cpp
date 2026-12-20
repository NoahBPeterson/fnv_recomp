#include "NiProcessorSpecificCode.h"
#include "NiTransform.h"
#include "fnv_asm_helpers.h"

namespace NiProcessorSpecificCode
{
    // PC 011AA04C / 011AA050, then the zero-filled CPU state at 011F4A50.
    VectorTransform TransformVectors = NiProcessorSpecificCode_TransformVectorsBasic;
    PointTransform TransformPoints = NiProcessorSpecificCode_TransformPointsBasic;
    int processor;
    bool identified;
    int features;
}

// @fnv 0x00a74d80
void __cdecl NiProcessorSpecificCode_SetVectorTransformFunction(NiProcessorSpecificCode::VectorTransform callback)
{
    NiProcessorSpecificCode::TransformVectors = callback;
}

// @fnv 0x00a74d90
void __cdecl NiProcessorSpecificCode_SetPointTransformFunction(NiProcessorSpecificCode::PointTransform callback)
{
    NiProcessorSpecificCode::TransformPoints = callback;
}

// @fnv 0x00a74da0
// src: COMMUNITY 0x00a74da0
void __cdecl NiProcessorSpecificCode_OptimizeMainEngineForProcessor()
{
    if (!NiProcessorSpecificCode::identified)
        NiProcessorSpecificCode_IdentifyProcessor();

    NiProcessorSpecificCode_SetPointTransformFunction(NiProcessorSpecificCode_TransformPointsBasic);
    NiProcessorSpecificCode_SetVectorTransformFunction(NiProcessorSpecificCode_TransformVectorsBasic);
    const int level = NiProcessorSpecificCode::processor;
    if (level > 0 && level <= 6)
    {
        NiProcessorSpecificCode_SetPointTransformFunction(NiTransformPointsPentium);
        NiProcessorSpecificCode_SetVectorTransformFunction(NiTransformVectorsPentium);
    }
}

// Transforms count points from in to out by the 3x3 matrix in xf, then scales and translates each result.
// @fnv 0x00a74bc0
// src: COMMUNITY 0x00a74bc0
void __cdecl NiProcessorSpecificCode_TransformPointsBasic(unsigned short count, const NiPoint3* in,
                                                       NiPoint3* out, const NiTransform* xf)
{
    for (unsigned int i = 0; i < count; ++i, ++in, ++out)
    {
        const auto& m = xf->m_Rotate.m_pEntry;
        out->x = (m[0][0] * in->x + in->y * m[0][1] + in->z * m[0][2]) * xf->m_fScale + xf->m_Translate.x;
        out->y = (m[1][0] * in->x + in->y * m[1][1] + in->z * m[1][2]) * xf->m_fScale + xf->m_Translate.y;
        out->z = (m[2][0] * in->x + in->y * m[2][1] + in->z * m[2][2]) * xf->m_fScale + xf->m_Translate.z;
    }
}

// @fnv 0x00a74cb0
// src: COMMUNITY 0x00a74cb0
void __cdecl NiProcessorSpecificCode_TransformVectorsBasic(unsigned short count, const NiPoint3* in,
                                                        NiPoint3* out, const NiMatrix3* matrix)
{
    for (unsigned int i = 0; i < count; ++i, ++in, ++out)
    {
        const auto& m = matrix->m_pEntry;
        out->x = m[0][0] * in->x + in->y * m[0][1] + in->z * m[0][2];
        out->y = m[1][0] * in->x + in->y * m[1][1] + in->z * m[1][2];
        out->z = m[2][0] * in->x + in->y * m[2][1] + in->z * m[2][2];
    }
}

// @fnv 0x00a74a10
// src: COMMUNITY 0x00a74a10
void NiProcessorSpecificCode_IdentifyProcessor()
{
    using namespace NiProcessorSpecificCode;
    identified = true;
    __try {
        fnv_CpuidMaxExtended(features);
    } __except (1) {
        processor = 0;
        return;
    }
    if (features & 0x80000000) {
        __try {
            fnv_CpuidLegacyExtended(features);
        } __except (1) {
            features = 0;
        }
        if (features & 0x80000000) {
            processor = 6;
            return;
        }
    }
    __try {
        fnv_CpuidFeatures(features);
    } __except (1) {
        processor = 0;
        return;
    }
    if ((features & 0x800000) == 0) {
        if ((features & 0x8000) == 0) {
            processor = 1;
            return;
        } else {
            processor = 3;
            return;
        }
    } else {
        if ((features & 0x8000) == 0) {
            processor = 2;
            return;
        } else {
            processor = 4;
        }
    }
    if ((features & 0x2000000) == 0) return;
    processor = 5;
}
