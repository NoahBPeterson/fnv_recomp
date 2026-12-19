// bsshader/bsshadersdm.cpp: BSShaderInitializer (3 functions)
#include "../../include/BSShaderProperty.h"
#include "../../include/NiViewerStrings.h"

#include "../../include/BSFadeNode.h"
#include "bsshadersdm_decls.h"
// BSShaderRenderUtility_bsshadersdm: local type (was include/BSShaderRenderUtility.h, which had no evidence of one real class); its methods are 0x00469860 TESDataHandler::IsFormIDCreated, 0x00b6ba70 BSShaderUtil::InitSDM, 0x00b6bb30 BSShaderUtil::RecursiveSetPropertyFadeAlpha, 0x00b6c0d0 BSShaderUtil::RenderScene
class AnimIdle;
class BSShaderAccumulator;
class NiCamera;

class BSShaderRenderUtility_bsshadersdm
{
public:
    bool IsRenderTargetId(unsigned int value);
    static void InitSDM();
    static void SetRenderCamera(NiCamera* camera, BSShaderAccumulator* accumulator, bool unused);
    static void SetRenderCamera(AnimIdle* camera, AnimIdle* accumulator, bool unused);
    static void SetRenderCamera(void* camera, unsigned int accumulator, bool unused);
    static void SetAlphaOnNode(NiNode* node, float alpha);
};

// @fnv 0x00bc2940
void BSShaderInitializer::InitializeMultiBounds()
{
    if (!DAT_01201f70)
    {
        BSFadeNode::InitializeMultiBounds();
        BSShaderRenderUtility_bsshadersdm::InitSDM();
        DAT_01201f70 = true;
    }
}

void __stdcall BoltShaderProperty_ExtendBolt(float, float);
void __stdcall BoltShaderProperty_CleanupBolt(float, float);
// Calls FUN_00bc2660 with a and b when flag is false, otherwise calls FUN_00bc1cc0 with a and c.
// @fnv 0x00bc28b0
// pdb: BoltShaderProperty::UpdateBolt | BoltShaderProperty.obj | debug, call graph (shared callers), medium
// pdb params: afTimeDelta, afDesiredBoltDistance, afSpeed, abCleanup
void __stdcall DispatchFloatPair(float afFirst, float afSecond, float afThird, bool abUseThird)
{
    if (!abUseThird)
    {
        BoltShaderProperty_ExtendBolt(afFirst, afSecond);
        return;
    }
    BoltShaderProperty_CleanupBolt(afFirst, afThird);
}

// Viewer-only declaration for slot +0x60 of the PC vtable at 0x010ba528.
class BoltShaderProperty : public BSShaderProperty
{
  public:
    void GetViewerStrings(NiViewerStringsArray* strings) override;
};

// @fnv 0x00bc28f0
void BoltShaderProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    BSShaderProperty::GetViewerStrings(strings);
    // 0x00fba9a0 initializes the descriptor at 0x01201f68 with this title.
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title("BoltShaderProperty"));
}
