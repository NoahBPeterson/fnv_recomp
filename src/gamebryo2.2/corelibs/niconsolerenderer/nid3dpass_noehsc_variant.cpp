
// to their real unit once identified.

#include "layout_support.h"
class NiD3DPass;
class NiD3DPixelShader;
class D3DRenderStateGroup;
class NiD3DShaderConstantMap;
struct BeamStage;
class NiD3DVertexShader;
#include "nid3dpass_types_NiTArray_NiPointer_NiD3DTextureStage__NiTNewInterface_NiPointer_NiD3DTextureStage_____.h"
#include "nid3dpass_decls.h"

// @fnv 0x00e7f0a0
D3DRenderStateGroup* CreateRenderStateGroups(unsigned count)
{
    return new D3DRenderStateGroup[count];
}

// @fnv 0x00e7e880
StageReturn* CreateStageArray(unsigned count)
{
    return new StageReturn[count];
}
