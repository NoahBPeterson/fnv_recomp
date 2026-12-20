// Shared by the renderer unit and the Win32 scene link check.
#include "NiDX9Renderer.h"
#include "NiSkinMatrices.h"
#include "fnv_dx9_render_state_bridge.h"

// @fnv 0x00e6fe30
void NiDX9Renderer::CalculateBoneMatrices(NiSkinInstance* skin, const NiTransform& world,
                                         bool transpose, unsigned rows, bool palettized)
{
    if (FnvSkin::MatricesCurrent(*skin, GetVertexBufferManager()->GetFrameID(), rows))
        return;
    const bool scaled = FnvSkin::UpdateMatrices(*skin, world, GetVertexBufferManager()->GetFrameID(),
                                                transpose, rows, palettized);
    FnvStartup::SetNonUnitScale(pRenderState, scaled);
}
