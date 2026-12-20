#include "NiProcessorSpecificCode.h"
#include "NiTransform.h"
#if defined(_M_IX86)
#include "fnv_x87_transforms.h"
#else
#include "fnv_asm_helpers.h"
#endif

// @fnv 0x00a74880
// src: COMMUNITY 0x00a74880
void __cdecl NiTransformVectorsPentium(unsigned short count, const NiPoint3* src, NiPoint3* dst,
                                        const NiMatrix3* matrix)
{
    unsigned int n = count;
#if defined(_M_IX86)
    fnv_X87TransformVectors(n, src, dst, matrix);
#else
    fnv_TransformVectors(n, src, dst, matrix);
#endif
}

// @fnv 0x00a74900
// src: COMMUNITY 0x00a74900
void __cdecl NiTransformPointsPentium(unsigned short count, const NiPoint3* src,
                                       NiPoint3* dst, const NiTransform* xf)
{
    // A74900 rounds the nine scaled coefficients before entering the x87 loop.
    NiMatrix3 scaled;
    for (unsigned int row = 0; row < 3; ++row)
        for (unsigned int col = 0; col < 3; ++col)
            scaled.m_pEntry[row][col] = xf->m_Rotate.m_pEntry[row][col] * xf->m_fScale;
    unsigned int n = count;
    NiMatrix3* matrix = &scaled;
    float tx = xf->m_Translate.x, ty = xf->m_Translate.y, tz = xf->m_Translate.z;
#if defined(_M_IX86)
    fnv_X87TransformPoints(n, src, dst, matrix, tx, ty, tz);
#else
    fnv_TransformPoints(n, src, dst, matrix, tx, ty, tz);
#endif
}
