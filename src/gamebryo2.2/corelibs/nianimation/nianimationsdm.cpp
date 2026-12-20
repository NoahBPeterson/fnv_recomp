
// src/gamebryo2.2/corelibs/nianimation/nianimationsdm.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nianimationsdm.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiStream.h"
#include "../../../../include/NiBoneLODController.h"
#include "../../../../include/NiTransformController.h"
#include "../../../../include/NiTransformData.h"
#include "../../../../include/NiTransformInterpolator.h"
#include "../../../../include/NiUVController.h"
#include "../../../../include/NiUVData.h"
#include "../../../../include/NiBoolTimelineInterpolator.h"
#include "NiBoolData.h"
#include "../../../../include/NiFloatData.h"
#include "../../../../include/NiFloatInterpolator.h"
#include "../../../../include/NiGeomMorpherController.h"
#include "../../../../include/NiMultiTargetTransformController.h"
#include "../../../../include/BSBlendTreadTransfInterpolator.h"
#include "../../../../include/BSMultiTargetTreadTransfController.h"
#include "../../../../include/NiLookAtInterpolator.h"
#include "../../../../include/NiPathInterpolator.h"
#include "../../../../include/NiPosData.h"
#include "../../../../include/NiMorphData.h"
#include "../../../../include/NiPoint3Interpolator.h"
#include "../../../../include/NiBlendAccumTransformInterpolator.h"
#include "../../../../include/NiBlendBoolInterpolator.h"
#include "../../../../include/NiBlendFloatInterpolator.h"
#include "../../../../include/NiBlendPoint3Interpolator.h"
#include "../../../../include/NiBlendQuaternionInterpolator.h"
#include "../../../../include/NiBlendColorInterpolator.h"
#include "../../../../include/NiBlendTransformInterpolator.h"
#include "../../../../include/NiColorData.h"
#include "../../../../include/NiColorInterpolator.h"
#include "../../../../include/NiBSplineData.h"
#include "../../../../include/NiBSplineBasisData.h"
#include "../../../../include/NiBSplineCompTransformInterpolator.h"
#include "../../../../include/NiBSplineCompFloatInterpolator.h"
#include "../../../../include/NiBSplineCompPoint3Interpolator.h"
#include "../../../../include/NiBSplineCompColorInterpolator.h"
#include "../../../../include/NiRotData.h"
#include "NiSequence.h"
#include "NiSequenceStreamHelper.h"
#include "NiTextKeyExtraData.h"

void __cdecl NiStream_UnregisterLoader(const char* pcClassName);
void __cdecl NiOldAnimationConverter_Convert(NiStream& stream, NiObject* object);
void __cdecl ClearNodeList();
void __cdecl ClearGlobalStrings();
void __cdecl ResetRegistry();
static bool g_bInitialized_011f369d;

static const char s_sz00[] = "NiAlphaController";
static const char s_sz01[] = "NiBlendAccumTransformInterpolator";
static const char s_sz02[] = "NiBlendBoolInterpolator";
static const char s_sz03[] = "NiBlendColorInterpolator";
static const char s_sz04[] = "NiBlendFloatInterpolator";
static const char s_sz05[] = "NiBlendPoint3Interpolator";
static const char s_sz06[] = "NiBlendQuaternionInterpolator";
static const char s_sz07[] = "NiBlendTransformInterpolator";
static const char s_sz08[] = "NiBoneLODController";
static const char s_sz09[] = "NiBoolData";
static const char s_sz10[] = "NiBoolInterpolator";
static const char s_sz11[] = "NiBoolTimelineInterpolator";
static const char s_sz12[] = "NiBSplineBasisData";
static const char s_sz13[] = "NiBSplineData";
static const char s_sz14[] = "NiBSplineColorInterpolator";
static const char s_sz15[] = "NiBSplineCompColorInterpolator";
static const char s_sz16[] = "NiBSplineCompFloatInterpolator";
static const char s_sz17[] = "NiBSplineCompPoint3Interpolator";
static const char s_sz18[] = "NiBSplineCompTransformInterpolator";
static const char s_sz19[] = "NiBSplineFloatInterpolator";
static const char s_sz20[] = "NiBSplinePoint3Interpolator";
static const char s_sz21[] = "NiBSplineTransformInterpolator";
static const char s_sz22[] = "NiColorData";
static const char s_sz23[] = "NiColorExtraDataController";
static const char s_sz24[] = "NiColorInterpolator";
static const char s_sz25[] = "NiControllerManager";
static const char s_sz26[] = "NiControllerSequence";
static const char s_sz27[] = "NiFlipController";
static const char s_sz28[] = "NiFloatData";
static const char s_sz29[] = "NiFloatExtraDataController";
static const char s_sz30[] = "NiFloatInterpolator";
static const char s_sz31[] = "NiFloatsExtraDataController";
static const char s_sz32[] = "NiFloatsExtraDataPoint3Controller";
static const char s_sz33[] = "NiGeomMorpherController";
static const char s_sz34[] = "NiKeyframeController";
static const char s_sz35[] = "NiKeyframeData";
static const char s_sz36[] = "NiKeyframeManager";
static const char s_sz37[] = "NiLightColorController";
static const char s_sz38[] = "NiLightDimmerController";
static const char s_sz39[] = "NiLookAtController";
static const char s_sz40[] = "NiLookAtInterpolator";
static const char s_sz41[] = "NiMaterialColorController";
static const char s_sz42[] = "NiMorphData";
static const char s_sz43[] = "NiMultiTargetTransformController";
static const char s_sz44[] = "NiPathController";
static const char s_sz45[] = "NiPathInterpolator";
static const char s_sz46[] = "NiPoint3Interpolator";
static const char s_sz47[] = "NiPosData";
static const char s_sz48[] = "NiQuaternionInterpolator";
static const char s_sz49[] = "NiRollController";
static const char s_sz50[] = "NiRotData";
static const char s_sz51[] = "NiSequence";
static const char s_sz52[] = "NiSequenceStreamHelper";
static const char s_sz53[] = "NiStringPalette";
static const char s_sz54[] = "NiTextKeyExtraData";
static const char s_sz55[] = "NiTextureTransformController";
static const char s_sz56[] = "NiTransformController";
static const char s_sz57[] = "NiTransformData";
static const char s_sz58[] = "NiTransformInterpolator";
static const char s_sz59[] = "NiUVController";
static const char s_sz60[] = "NiUVData";
static const char s_sz61[] = "NiVisController";
static const char s_sz62[] = "BSAnimNotes";
static const char s_sz63[] = "BSGrabIKNote";
static const char s_sz64[] = "BSLookIKNote";
static const char s_sz65[] = "BSRotAccumTransfInterpolator";
static const char s_sz66[] = "BSTreadTransfInterpolator";
static const char s_sz67[] = "BSBlendTreadTransfInterpolator";
static const char s_sz68[] = "BSMultiTargetTreadTransfController";
static const char s_sz69[] = "BSFrustumFOVController";
static const char s_sz70[] = "NiVisData";
__declspec(selectany) extern const char g_szShutdownEnd[] = "";

// @fnv 0x00a2de70
void __cdecl ShutdownAnimationClasses()
{
    if (!g_bInitialized_011f369d)
        return;
    g_bInitialized_011f369d = false;
    NiStream_UnregisterLoader(s_sz00);
    NiStream_UnregisterLoader(s_sz01);
    NiStream_UnregisterLoader(s_sz02);
    NiStream_UnregisterLoader(s_sz03);
    NiStream_UnregisterLoader(s_sz04);
    NiStream_UnregisterLoader(s_sz05);
    NiStream_UnregisterLoader(s_sz06);
    NiStream_UnregisterLoader(s_sz07);
    NiStream_UnregisterLoader(s_sz08);
    NiStream_UnregisterLoader(s_sz09);
    NiStream_UnregisterLoader(s_sz10);
    NiStream_UnregisterLoader(s_sz11);
    NiStream_UnregisterLoader(s_sz12);
    NiStream_UnregisterLoader(s_sz13);
    NiStream_UnregisterLoader(s_sz14);
    NiStream_UnregisterLoader(s_sz15);
    NiStream_UnregisterLoader(s_sz16);
    NiStream_UnregisterLoader(s_sz17);
    NiStream_UnregisterLoader(s_sz18);
    NiStream_UnregisterLoader(s_sz19);
    NiStream_UnregisterLoader(s_sz20);
    NiStream_UnregisterLoader(s_sz21);
    NiStream_UnregisterLoader(s_sz22);
    NiStream_UnregisterLoader(s_sz23);
    NiStream_UnregisterLoader(s_sz24);
    NiStream_UnregisterLoader(s_sz25);
    NiStream_UnregisterLoader(s_sz26);
    NiStream_UnregisterLoader(s_sz27);
    NiStream_UnregisterLoader(s_sz28);
    NiStream_UnregisterLoader(s_sz29);
    NiStream_UnregisterLoader(s_sz30);
    NiStream_UnregisterLoader(s_sz31);
    NiStream_UnregisterLoader(s_sz32);
    NiStream_UnregisterLoader(s_sz33);
    NiStream_UnregisterLoader(s_sz34);
    NiStream_UnregisterLoader(s_sz35);
    NiStream_UnregisterLoader(s_sz36);
    NiStream_UnregisterLoader(s_sz37);
    NiStream_UnregisterLoader(s_sz38);
    NiStream_UnregisterLoader(s_sz39);
    NiStream_UnregisterLoader(s_sz40);
    NiStream_UnregisterLoader(s_sz41);
    NiStream_UnregisterLoader(s_sz42);
    NiStream_UnregisterLoader(s_sz43);
    NiStream_UnregisterLoader(s_sz44);
    NiStream_UnregisterLoader(s_sz45);
    NiStream_UnregisterLoader(s_sz46);
    NiStream_UnregisterLoader(s_sz47);
    NiStream_UnregisterLoader(s_sz48);
    NiStream_UnregisterLoader(s_sz49);
    NiStream_UnregisterLoader(s_sz50);
    NiStream_UnregisterLoader(s_sz51);
    NiStream_UnregisterLoader(s_sz52);
    NiStream_UnregisterLoader(s_sz53);
    NiStream_UnregisterLoader(s_sz54);
    NiStream_UnregisterLoader(s_sz55);
    NiStream_UnregisterLoader(s_sz56);
    NiStream_UnregisterLoader(s_sz57);
    NiStream_UnregisterLoader(s_sz58);
    NiStream_UnregisterLoader(s_sz59);
    NiStream_UnregisterLoader(s_sz60);
    NiStream_UnregisterLoader(s_sz61);
    NiStream_UnregisterLoader(s_sz62);
    NiStream_UnregisterLoader(s_sz63);
    NiStream_UnregisterLoader(s_sz64);
    NiStream_UnregisterLoader(s_sz65);
    NiStream_UnregisterLoader(s_sz66);
    NiStream_UnregisterLoader(s_sz67);
    NiStream_UnregisterLoader(s_sz68);
    NiStream_UnregisterLoader(s_sz69);
    NiStream_UnregisterLoader(s_sz70);
    NiStream::RemovePostProcess(NiOldAnimationConverter_Convert);
    ClearNodeList();
    ClearGlobalStrings();
    ResetRegistry();
}

void FUN_00a64900(const char*, void (*)());
void NiActorManager__SDMInit();
void CreateFloatInterpController();
void NiColorExtraDataController_CreateObject();
void NiControllerManager_CreateObject();
void NiControllerSequence_CreateObject();
void CreateNiFlipController();
void NiFloatExtraDataController_CreateObject();
void NiFloatsExtraDataController_CreateObject();
void NiFloatsExtraDataPoint3Controller_CreateObject();
void NiKeyframeManager_CreateObject();
void NiLightColorController_CreateObject();
void NiLightDimmerController_CreateObject();
void CreateMorphData();
void NiMaterialColorController_CreateObject();
void NiPathController_CreateObject();
void CreateNiQuaternionInterpolator();
void NiRollController_CreateObject();
void NiStringPalette_CreateObject();
void NiTextureTransformController_CreateObject();
void NiVisController_CreateObject();
void BSAnimNotes_CreateObject();
void BSGrabIKNote_CreateObject();
void CreateLookIKNote();
void CreateRotAccumTransfInterpolator();
void CreateDerivedA43370();
void BSFrustumFOVController_CreateObject();
// @fnv 0x00a2d8a0
// src: COMMUNITY 0x00a2d8a0
// pdb: NiAnimationSDM::Init | NiAnimationSDM.obj | retail, upstream name already matches, high
void NiAnimationSDM_Init()
{
    if (!g_bInitialized_011f369d)
    {
        g_bInitialized_011f369d = true;
        FUN_00a64900(s_sz00, CreateFloatInterpController);
        NiStream::RegisterObjectLoader(s_sz01, NiBlendAccumTransformInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz02, NiBlendBoolInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz03, NiBlendColorInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz04, NiBlendFloatInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz05, NiBlendPoint3Interpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz06, NiBlendQuaternionInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz07, NiBlendTransformInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz08, NiBoneLODController::CreateObject);
        NiStream::RegisterObjectLoader(s_sz09, NiBoolData::CreateObject);
        NiStream::RegisterObjectLoader(s_sz10, NiBoolInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz11, NiBoolTimelineInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz12, NiBSplineBasisData::CreateObject);
        NiStream::RegisterObjectLoader(s_sz13, NiBSplineData::CreateObject);
        NiStream::RegisterObjectLoader(s_sz14, NiBSplineColorInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz15, NiBSplineCompColorInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz16, NiBSplineCompFloatInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz17, NiBSplineCompPoint3Interpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz18, NiBSplineCompTransformInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz19, NiBSplineFloatInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz20, NiBSplinePoint3Interpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz21, NiBSplineTransformInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz22, NiColorData::CreateObject);
        FUN_00a64900(s_sz23, NiColorExtraDataController_CreateObject);
        NiStream::RegisterObjectLoader(s_sz24, NiColorInterpolator::CreateObject);
        FUN_00a64900(s_sz25, NiControllerManager_CreateObject);
        FUN_00a64900(s_sz26, NiControllerSequence_CreateObject);
        FUN_00a64900(s_sz27, CreateNiFlipController);
        NiStream::RegisterObjectLoader(s_sz28, NiFloatData::CreateObject);
        FUN_00a64900(s_sz29, NiFloatExtraDataController_CreateObject);
        NiStream::RegisterObjectLoader(s_sz30, NiFloatInterpolator::CreateObject);
        FUN_00a64900(s_sz31, NiFloatsExtraDataController_CreateObject);
        FUN_00a64900(s_sz32, NiFloatsExtraDataPoint3Controller_CreateObject);
        NiStream::RegisterObjectLoader(s_sz33, NiGeomMorpherController::CreateObject);
        NiStream::RegisterObjectLoader(s_sz34, NiTransformController::CreateObject);
        NiStream::RegisterObjectLoader(s_sz35, NiTransformData::CreateObject);
        FUN_00a64900(s_sz36, NiKeyframeManager_CreateObject);
        FUN_00a64900(s_sz37, NiLightColorController_CreateObject);
        FUN_00a64900(s_sz38, NiLightDimmerController_CreateObject);
        FUN_00a64900(s_sz39, CreateMorphData);
        NiStream::RegisterObjectLoader(s_sz40, NiLookAtInterpolator::CreateObject);
        FUN_00a64900(s_sz41, NiMaterialColorController_CreateObject);
        NiStream::RegisterObjectLoader(s_sz42, NiMorphData::CreateObject);
        NiStream::RegisterObjectLoader(s_sz43, NiMultiTargetTransformController::CreateObject);
        FUN_00a64900(s_sz44, NiPathController_CreateObject);
        NiStream::RegisterObjectLoader(s_sz45, NiPathInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz46, NiPoint3Interpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz47, NiPosData::CreateObject);
        FUN_00a64900(s_sz48, CreateNiQuaternionInterpolator);
        FUN_00a64900(s_sz49, NiRollController_CreateObject);
        NiStream::RegisterObjectLoader(s_sz50, NiRotData::CreateObject);
        NiStream::RegisterObjectLoader(s_sz51, NiSequence::CreateObject);
        NiStream::RegisterObjectLoader(s_sz52, NiSequenceStreamHelper::CreateObject);
        FUN_00a64900(s_sz53, NiStringPalette_CreateObject);
        NiStream::RegisterObjectLoader(s_sz54, NiTextKeyExtraData::CreateObject);
        FUN_00a64900(s_sz55, NiTextureTransformController_CreateObject);
        NiStream::RegisterObjectLoader(s_sz56, NiTransformController::CreateObject);
        NiStream::RegisterObjectLoader(s_sz57, NiTransformData::CreateObject);
        NiStream::RegisterObjectLoader(s_sz58, NiTransformInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz59, NiUVController::CreateObject);
        NiStream::RegisterObjectLoader(s_sz60, NiUVData::CreateObject);
        FUN_00a64900(s_sz61, NiVisController_CreateObject);
        FUN_00a64900(s_sz62, BSAnimNotes_CreateObject);
        FUN_00a64900(s_sz63, BSGrabIKNote_CreateObject);
        FUN_00a64900(s_sz64, CreateLookIKNote);
        FUN_00a64900(s_sz65, CreateRotAccumTransfInterpolator);
        FUN_00a64900(s_sz66, CreateDerivedA43370);
        NiStream::RegisterObjectLoader(s_sz67, BSBlendTreadTransfInterpolator::CreateObject);
        NiStream::RegisterObjectLoader(s_sz68, BSMultiTargetTreadTransfController::CreateObject);
        FUN_00a64900(s_sz69, BSFrustumFOVController_CreateObject);
        NiStream::RegisterObjectLoader(s_sz70, NiBoolData::CreateObject);
        NiStream::RegisterPostProcess(NiOldAnimationConverter_Convert);
        NiActorManager__SDMInit();
    }
}
