
// src/bsshader/bsshaderutil_decl_variant.cpp - declaration variant unit created 2026-10-26 by decl_variants.py for paused function 0x00b6bee0: the skeleton of src/bsshader/bsshaderutil.cpp
// with declarations corrected to what the original code does (bsshaderutil_decls.h: virtual void vfn_48() = 0; -> virtual void vfn_48(void* a, void* b, int c) =; bsshaderutil_decls.h: virtual void Unk_2A() = 0; virtual void Un -> virtual void Unk_2A() = 0; virtual void Un). Move the function to its real unit once
// that unit declares it this way.

#define FNV64_NIPOINTER_INLINE_BODIES
#include "bsshaderutil_decls_decl_bsshaderutil.h"
#include "../../include/BSBatchRendererIndex.h"
#include "../../include/BSShaderAccumulator.h"

inline void NiRefObject::IncRefCount()
{
    InterlockedIncrement(reinterpret_cast<volatile long*>(&m_uiRefCount));
}
inline void NiRefObject::DecRefCount()
{
    if (InterlockedDecrement(reinterpret_cast<volatile long*>(&m_uiRefCount)) == 0)
        DeleteThis();
}
// @fnv 0x00b6bee0
// src: COMMUNITY 0x00b6bee0
// pdb: BSShaderUtil::AccumulateScene | BSShaderUtil.obj | retail, upstream name already matches, high
// pdb params: apCamera, apScene, aCuller
// pdb locals: prenderer, spaccum
void BSShaderUtil_AccumulateScene(void* apCamera, void* apScene, BSShaderAccumulatorView* aCuller)
{
    if (NiRenderer::ms_pRenderer && apCamera && apScene)
    {
        if (BSBatchRendererIndex == 0)
        {
            NiPointer<NiAccumulator> guard(NiRenderer::ms_pRenderer->GetAccumulator());
            NiRenderer::ms_pRenderer->SetAccumulator(static_cast<BSShaderAccumulator*>(aCuller->texture.m_pObject));
        }
        // PC +0xc4 is the culler's accumulator, not a texture.
        BSShaderManager::SetAccumulator(static_cast<BSShaderAccumulator*>(aCuller->texture.m_pObject));
        aCuller->vfn_48(apCamera, apScene, 0);
    }
}
