
// src/gamebryo2.2/corelibs/nimain/nimainsdm.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nimainsdm.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiPoint3.h"
#include "NiProcessorSpecificCode.h"
#include "NiTrigTables.h"
#include "../../../../include/NiDefaultBound.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiSourceTexture.h"
#include "../../../../include/NiSkinInstance.h"
#include "../../../../include/NiSkinData.h"
#include "../../../../include/NiCamera.h"
#include "../../../../include/NiRangeLODData.h"
#include "../../../../include/NiShadeProperty.h"
#include "../../../../include/NiSwitchNode.h"
#include "../../../../include/NiLODNode.h"
#include "../../../../include/NiScreenLODData.h"
#include "../../../../include/NiSortAdjustNode.h"
#include "../../../../include/NiAmbientLight.h"
#include "../../../../include/NiDirectionalLight.h"
#include "../../../../include/NiPointLight.h"
#include "../../../../include/NiAlphaProperty.h"
#include "NiVertexColorProperty.h"
#include "NiSpecularProperty.h"
#include "NiTexturingProperty.h"
#include "NiTriShape.h"
#include "NiTriStrips.h"
#include "NiTriShapeDynamicData.h"
#include "NiTriStripsDynamicData.h"

struct MM
{
    void __thiscall _DeallocateAlias(void*);
};
extern MM g_memoryManager;
extern void* DAT_011c5f54;
// @fnv 0x00a8a200
// pdb: NiTAbstractPoolAllocator<unsigned int>::_SDMShutdown | NiMainSDM.obj | retail, object-file gap fill, high
// pdb locals: pkCurr, pkNext
template <class T> struct PoolAllocatorBase
{
    struct LinkedListEntry
    {
        LinkedListEntry* next;
    };
    static LinkedListEntry* ms_pFreeList;
};
// src: XBOX_RETAIL_PDB 0x00a8a200 (was COMMUNITY)
void NiTAbstractPoolAllocator_unsigned_int__SDMShutdown()
{
    void* p = DAT_011c5f54;
    if (p)
    {
        do
        {
            void* n = *(void**)p;
            g_memoryManager._DeallocateAlias(p);
            p = n;
        } while (p);
    }
    DAT_011c5f54 = 0;
    PoolAllocatorBase<unsigned int>::ms_pFreeList = 0;
}

namespace fnv_00a8a240 {
struct MM
{
    void _DeallocateAlias(void*);
};
extern MM g_memoryManager;
extern void* DAT_011f6034;
extern void* DAT_011f6038;
// Walks the linked list starting at DAT_011f6034, deallocating each node, then clears DAT_011f6038 and DAT_011f6034.
// @fnv 0x00a8a240
// src: XBOX_RETAIL_PDB 0x00a8a240
// pdb: NiTAbstractPoolAllocatorSingleThread<unsigned int>::_SDMShutdown | NiMainSDM.obj | retail, object-file gap fill, high
// pdb locals: pkCurr, pkNext
void NiTAbstractPoolAllocatorSingleThread_unsigned_int__SDMShutdown()
{
    void* pCurrent = DAT_011f6034;
    if (pCurrent)
    {
        do
        {
            void* next = *(void**)pCurrent;
            g_memoryManager._DeallocateAlias(pCurrent);
            pCurrent = next;
        } while (pCurrent);
    }
    *(void* volatile*)&DAT_011f6038 = 0;
    *(void* volatile*)&DAT_011f6034 = 0;
}
}  // namespace fnv_00a8a240


struct FUN_00a8f730
{
    static void Release();
};

struct FUN_00a928b0_shell
{
    static void NiTextureEffect__SDMShutdown();
};

void __cdecl NiGlobalStringTable__SDMShutdown();
void __cdecl ReleasePendingTable();
void __cdecl NiRenderer__SDMShutdown();
void __cdecl NiStream__SDMShutdown();
void __cdecl NiTexturingProperty__SDMShutdown();
void __cdecl NiStencilProperty__SDMShutdown();
void __cdecl NiMaterialProperty__SDMShutdown();
void __cdecl NiImageConverter__SDMShutdown();
void __cdecl NiTAbstractPoolAllocatorSingleThread_unsigned_int__SDMShutdown();
void __cdecl NiCullingProperty__SDMShutdown();
void __cdecl NiSingleShaderMaterialLibrary__SDMShutdown();
void __cdecl NiMaterialLibrary__SDMShutdown();
void __cdecl DestroyGlobalPool();
void __cdecl NiFogProperty__SDMShutdown();
void __cdecl NiMetricsLayer__SDMShutdown();
void __cdecl DestroyPairArrays();

extern char DAT_011f5b80;

extern char const* const g_011f4428_arg0;
extern char const* const g_011f4a04_arg0;
extern char const* const g_011f4a0c_arg0;
extern char const* const g_011f4a30_arg0;
extern char const* const g_011f4a38_arg0;
extern char const* const g_011f4a48_arg0;
extern char const* const g_011f4a5c_arg0;
extern char const* const g_011f4a80_arg0;
extern char const* const g_011f4a90_arg0;
extern char const* const g_011f4aa0_arg0;
extern char const* const g_011f4aac_arg0;
extern char const* const g_011f4ab8_arg0;
extern char const* const g_011f5b1c_arg0;
extern char const* const g_011f5b48_arg0;
extern char const* const g_011f5b50_arg0;
extern char const* const g_011f5b60_arg0;
extern char const* const g_011f5b68_arg0;
extern char const* const g_011f5b78_arg0;
extern char const* const g_011f5b88_arg0;
extern char const* const g_011f5c08_arg0;
extern char const* const g_011f5d20_arg0;
extern char const* const g_011f5e54_arg0;
extern char const* const g_011f5e5c_arg0;
extern char const* const g_011f5e64_arg0;
extern char const* const g_011f5e6c_arg0;
extern char const* const g_011f5e84_arg0;
extern char const* const g_011f5e94_arg0;
extern char const* const g_011f5eac_arg0;
extern char const* const g_011f5ebc_arg0;
extern char const* const g_011f5ec4_arg0;
extern char const* const g_011f5ee0_arg0;
extern char const* const g_011f5ef0_arg0;
extern char const* const g_011f5f0c_arg0;
extern char const* const g_011f5f14_arg0;
extern char const* const g_011f5f24_arg0;
extern char const* const g_011f5f2c_arg0;
extern char const* const g_011f5f34_arg0;
extern char const* const g_011f5f40_arg0;
extern char const* const g_011f5f48_arg0;
extern char const* const g_011f5f54_arg0;
extern char const* const g_011f5f5c_arg0;
extern char const* const g_011f5f64_arg0;
extern char const* const g_011f5f74_arg0;

extern char const* const DAT_0109f0a0;

// @fnv 0x00a8a280
// src: COMMUNITY 0x00a8a280
// pdb: NiMainSDM::Shutdown | NiMainSDM.obj | retail, string-set bridge, high
void __cdecl NiMainSDM_Shutdown()
{
    if (DAT_011f5b80)
    {
        DAT_011f5b80 = 0;

        NiStream::UnregisterObjectLoader((char const*)&g_011f4aac_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f4a30_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f74_arg0);
        NiStream::UnregisterObjectLoader("NiAlphaProperty");
        NiStream::UnregisterObjectLoader("NiAmbientLight");
        NiStream::UnregisterObjectLoader((char const*)&g_011f5d20_arg0);
        NiStream::UnregisterObjectLoader("NiAutoNormalParticles");
        NiStream::UnregisterObjectLoader("NiAutoNormalParticlesData");
        NiStream::UnregisterObjectLoader((char const*)&g_011f4aa0_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f4ab8_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f5c_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f54_arg0);
        NiStream::UnregisterObjectLoader("NiCamera");
        NiStream::UnregisterObjectLoader("NiClusterAccumulator");
        NiStream::UnregisterObjectLoader("NiCollisionSwitch");
        NiStream::UnregisterObjectLoader((char const*)&g_011f5b68_arg0);

        NiStream::UnregisterObjectLoader((char const*)&g_011f4a04_arg0);
        NiStream::UnregisterObjectLoader("NiDirectionalLight");
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f48_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f4a80_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f40_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5b60_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f34_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f2c_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f24_arg0);
        NiStream::UnregisterObjectLoader("NiLODNode");
        NiStream::UnregisterObjectLoader((char const*)&g_011f4a48_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5b88_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f4a5c_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f4428_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5c08_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f14_arg0);

        NiStream::UnregisterObjectLoader((char const*)&g_011f5f0c_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5f64_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5ef0_arg0);
        NiStream::UnregisterObjectLoader((char const*)&DAT_0109f0a0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f4a90_arg0);
        NiStream::UnregisterObjectLoader("NiPointLight");
        NiStream::UnregisterObjectLoader("NiRangeLODData");
        NiStream::UnregisterObjectLoader("NiRotatingParticles");
        NiStream::UnregisterObjectLoader("NiRotatingParticlesData");
        NiStream::UnregisterObjectLoader("NiScreenLODData");
        NiStream::UnregisterObjectLoader((char const*)&g_011f5ee0_arg0);
        NiStream::UnregisterObjectLoader("NiShadeProperty");
        NiStream::UnregisterObjectLoader("NiSkinData");
        NiStream::UnregisterObjectLoader("NiSkinInstance");
        NiStream::UnregisterObjectLoader((char const*)&g_011f5b1c_arg0);
        NiStream::UnregisterObjectLoader("NiSortAdjustNode");

        NiStream::UnregisterObjectLoader((char const*)&g_011f5b48_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5b50_arg0);
        NiStream::UnregisterObjectLoader("NiSourceTexture");
        NiStream::UnregisterObjectLoader("NiSpecularProperty");
        NiStream::UnregisterObjectLoader((char const*)&g_011f5ec4_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f4a0c_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f4a38_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5ebc_arg0);
        NiStream::UnregisterObjectLoader("NiSwitchNode");
        NiStream::UnregisterObjectLoader((char const*)&g_011f5eac_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5e94_arg0);
        NiStream::UnregisterObjectLoader("NiTexturingProperty");
        NiStream::UnregisterObjectLoader("NiTriShape");
        NiStream::UnregisterObjectLoader("NiTriShapeData");
        NiStream::UnregisterObjectLoader("NiTriShapeDynamicData");
        NiStream::UnregisterObjectLoader("NiTriStrips");

        NiStream::UnregisterObjectLoader("NiTriStripsData");
        NiStream::UnregisterObjectLoader("NiTriStripsDynamicData");
        NiStream::UnregisterObjectLoader((char const*)&g_011f5e84_arg0);
        NiStream::UnregisterObjectLoader("NiVertexColorProperty");
        NiStream::UnregisterObjectLoader((char const*)&g_011f5b78_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5e5c_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5e54_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5e64_arg0);
        NiStream::UnregisterObjectLoader((char const*)&g_011f5e6c_arg0);

        DestroyPairArrays();
        FUN_00a928b0_shell::NiTextureEffect__SDMShutdown();
        NiAlphaProperty__SDMShutdown();
        NiFogProperty__SDMShutdown();
        NiMaterialProperty__SDMShutdown();
        NiMetricsLayer__SDMShutdown();
        NiShadeProperty__SDMShutdown();
        NiStencilProperty__SDMShutdown();
        NiTexturingProperty__SDMShutdown();
        NiCullingProperty__SDMShutdown();
        NiImageConverter__SDMShutdown();
        NiStream__SDMShutdown();
        NiRenderer__SDMShutdown();
        DestroyGlobalPool();
        ReleasePendingTable();
        NiPoint3::ShutdownPoint3();
        FUN_00a8f730::Release();
        NiSingleShaderMaterialLibrary__SDMShutdown();
        NiMaterialLibrary__SDMShutdown();
        NiTAbstractPoolAllocator_unsigned_int__SDMShutdown();
        NiTAbstractPoolAllocatorSingleThread_unsigned_int__SDMShutdown();
        NiGlobalStringTable__SDMShutdown();
    }
}

extern char DAT_011f5b80;
void __cdecl NiGlobalStringTable__SDMInit();
void __cdecl FUN_00a9c2a0();
void __cdecl FUN_00a927e0();
void __cdecl NiFogProperty__SDMInit();
void __cdecl NiMaterialProperty__SDMInit();
void __cdecl Object_DoNothing();
void __cdecl NiShaderConstantMapEntry__SDMInit();
void __cdecl NiStencilProperty__SDMInit();
void __cdecl CreateCullingProperty();
void __cdecl CreateImageConverter();
void __cdecl NiStream__SDMInit();
void __cdecl BSPackedAdditionalGeometryData_CreateObject();
void __cdecl NiAdditionalGeometryData_CreateObject();
void __cdecl CreateNiAlphaAccumulator();
void __cdecl CreateProperty();
void __cdecl NiParticles_CreateObject();
void __cdecl NiParticlesData_CreateObject();
void __cdecl NiBillboardNode_CreateObject();
void __cdecl NiBinaryExtraData_CreateObject();
void __cdecl NiBooleanExtraData_CreateObject();
void __cdecl CreateNiParticleObject();
void __cdecl NiNode_CreateObject();
void __cdecl NiColorExtraData_CreateObject();
void __cdecl NiDefaultAVObjectPalette_CreateObject();
void __cdecl NiDitherProperty_CreateObject();
void __cdecl NiExtraData_CreateObject();
void __cdecl NiFloatExtraData_CreateObject();
void __cdecl NiFloatsExtraData_CreateObject();
void __cdecl CreateNiFogProperty();
void __cdecl NiIntegerExtraData_CreateObject();
void __cdecl NiIntegersExtraData_CreateObject();
void __cdecl CreateSceneFactoryObject();
void __cdecl CreateNiPairHolder();
void __cdecl NiMaterialProperty_CreateObject();
void __cdecl NiPalette_CreateObject();
void __cdecl NiParticleMeshes_CreateObject();
void __cdecl NiParticleMeshesData_CreateObject();
void __cdecl NiPersistentSrcTextureRendererData_CreateObject();
void __cdecl CreateSpawnedPixelData();
void __cdecl CreateObj_a96();
void __cdecl NiScreenElements_CreateObject();
void __cdecl CreateBA87920Object();
void __cdecl NiScreenTexture_CreateObject();
void __cdecl BSDismemberSkinInstance_CreateObject();
void __cdecl NiSkinPartition_CreateObject();
NiObject* __cdecl CreateNiSourceCubeMap();
void __cdecl NiSpotLight_CreateObject();
void __cdecl NiStencilProperty_CreateObject();
void __cdecl NiStringExtraData_CreateObject();
void __cdecl NiStringsExtraData_CreateObject();
void __cdecl NiSwitchStringExtraData_CreateObject();
void __cdecl NiTextureEffect_CreateObject();
void __cdecl BSSegmentedTriShape_CreateObject();
void __cdecl NiVectorExtraData_CreateObject();
void __cdecl CreateNiExtraData();
void __cdecl NiScreenSpaceCamera_CreateObject();
void __cdecl NiScreenGeometry_CreateObject();
void __cdecl NiScreenGeometryData_CreateObject();
void __cdecl NiScreenPolygon_CreateObject();
void __cdecl NiScreenGeometryData__SDMInit();
void __cdecl FUN_00a62110();
void __cdecl NiSingleShaderMaterialLibrary__SDMInit();
void __cdecl CreateSdmDerived();
extern const char DAT_0109df08;
extern const char DAT_0109d378;
extern const char DAT_0109f220;
extern const char DAT_0109f1fc;
extern const char DAT_0109f1e4;
extern const char DAT_0109f1c8;
extern const char DAT_0109dec4;
extern const char DAT_0109df58;
extern const char DAT_0109f1b4;
extern const char DAT_0109f1a8;
extern const char DAT_0109f190;
extern const char DAT_0109b0f8;
extern const char DAT_0109ed6c;
extern const char DAT_0109ca34;
extern const char DAT_0109f17c;
extern const char DAT_0109dab0;
extern const char DAT_0109f168;
extern const char DAT_0109ecb0;
extern const char DAT_0109f158;
extern const char DAT_0109f144;
extern const char DAT_0109f130;
extern const char DAT_0109d64c;
extern const char DAT_0109f118;
extern const char DAT_0109d79c;
extern const char DAT_0109b6b8;
extern const char DAT_0109f10c;
extern const char DAT_0109f0f8;
extern const char DAT_0109f0e0;
extern const char DAT_0109f0d4;
extern const char DAT_0109f0c4;
extern const char DAT_0109dc94;
extern const char DAT_0109f07c;
extern const char DAT_0109f064;
extern const char DAT_0109ea78;
extern const char DAT_0109ebd4;
extern const char DAT_0109f044;
extern const char DAT_0109c808;
extern const char DAT_0109e560;
extern const char DAT_0109f010;
extern const char DAT_0109cb84;
extern const char DAT_0109d43c;
extern const char DAT_0109effc;
extern const char DAT_0109efd4;
extern const char DAT_0109efc4;
extern const char DAT_0109e96c;
extern const char DAT_0109ef98;
extern const char DAT_0109ef30;
extern const char DAT_0109ef84;
extern const char DAT_0109ef70;
extern const char DAT_0109ef58;
extern const char DAT_0109ef48;
void __cdecl FUN_00a64900(const void*, void(__cdecl*)());
// Runs one-time initialization guarded by DAT_011f5b80: calls setup routines, resets DAT_011f4294/DAT_011f4288, and registers many handlers via FUN_00a64900.
// @fnv 0x00a89cc0
// pdb: NiMainSDM::Init | NiMainSDM.obj | retail, string-set bridge, high
void __cdecl InitializeGameSystems()
{
    if (DAT_011f5b80 == 0)
    {
        DAT_011f5b80 = 1;
        NiGlobalStringTable__SDMInit();
        InitTrigTables();
        FUN_00a9c2a0();
        FUN_00a927e0();
        NiAlphaProperty__SDMInit();
        NiFogProperty__SDMInit();
        NiMaterialProperty__SDMInit();
        Object_DoNothing();
        NiShadeProperty__SDMInit();
        NiShaderConstantMapEntry__SDMInit();
        NiStencilProperty__SDMInit();
        NiTexturingProperty::SDMInit();
        CreateCullingProperty();
        DAT_011f4288.m_fRadius = 0.0f;
        DAT_011f4288.m_kCenter = NiPoint3::ZERO;
        CreateImageConverter();
        NiStream__SDMInit();
        FUN_00a64900(&DAT_0109df08, BSPackedAdditionalGeometryData_CreateObject);
        FUN_00a64900(&DAT_0109d378, NiAdditionalGeometryData_CreateObject);
        FUN_00a64900(&DAT_0109f220, CreateNiAlphaAccumulator);
        NiStream::RegisterObjectLoader("NiAlphaProperty", NiAlphaProperty::CreateObject);
        NiStream::RegisterObjectLoader("NiAmbientLight", NiAmbientLight::CreateObject);
        FUN_00a64900(&DAT_0109f1fc, CreateProperty);
        FUN_00a64900(&DAT_0109f1e4, NiParticles_CreateObject);
        FUN_00a64900(&DAT_0109f1c8, NiParticlesData_CreateObject);
        FUN_00a64900(&DAT_0109dec4, NiBillboardNode_CreateObject);
        FUN_00a64900(&DAT_0109df58, NiBinaryExtraData_CreateObject);
        FUN_00a64900(&DAT_0109f1b4, NiBooleanExtraData_CreateObject);
        FUN_00a64900(&DAT_0109f1a8, CreateNiParticleObject);
        NiStream::RegisterObjectLoader("NiCamera", NiCamera::CreateObject);
        FUN_00a64900(&DAT_0109f190, CreateNiAlphaAccumulator);
        FUN_00a64900(&DAT_0109b0f8, NiNode_CreateObject);
        FUN_00a64900(&DAT_0109ed6c, NiColorExtraData_CreateObject);
        FUN_00a64900(&DAT_0109ca34, NiDefaultAVObjectPalette_CreateObject);
        NiStream::RegisterObjectLoader("NiDirectionalLight", NiDirectionalLight::CreateObject);
        FUN_00a64900(&DAT_0109f17c, NiDitherProperty_CreateObject);
        FUN_00a64900(&DAT_0109dab0, NiExtraData_CreateObject);
        FUN_00a64900(&DAT_0109f168, NiFloatExtraData_CreateObject);
        FUN_00a64900(&DAT_0109ecb0, NiFloatsExtraData_CreateObject);
        FUN_00a64900(&DAT_0109f158, CreateNiFogProperty);
        FUN_00a64900(&DAT_0109f144, NiIntegerExtraData_CreateObject);
        FUN_00a64900(&DAT_0109f130, NiIntegersExtraData_CreateObject);
        NiStream::RegisterObjectLoader("NiLODNode", NiLODNode::CreateObject);
        FUN_00a64900(&DAT_0109d64c, CreateSceneFactoryObject);
        FUN_00a64900(&DAT_0109f118, CreateNiPairHolder);
        FUN_00a64900(&DAT_0109d79c, NiMaterialProperty_CreateObject);
        FUN_00a64900(&DAT_0109b6b8, NiNode_CreateObject);
        FUN_00a64900(&DAT_0109f10c, NiPalette_CreateObject);
        FUN_00a64900(&DAT_0109f0f8, NiParticleMeshes_CreateObject);
        FUN_00a64900(&DAT_0109f0e0, NiParticleMeshesData_CreateObject);
        FUN_00a64900(&DAT_0109f0d4, NiParticles_CreateObject);
        FUN_00a64900(&DAT_0109f0c4, NiParticlesData_CreateObject);
        FUN_00a64900(&DAT_0109f0a0, NiPersistentSrcTextureRendererData_CreateObject);
        FUN_00a64900(&DAT_0109dc94, CreateSpawnedPixelData);
        NiStream::RegisterObjectLoader("NiPointLight", NiPointLight::CreateObject);
        NiStream::RegisterObjectLoader("NiRangeLODData", CreateRangeLODData);
        FUN_00a64900(&DAT_0109f07c, NiParticles_CreateObject);
        FUN_00a64900(&DAT_0109f064, CreateObj_a96);
        NiStream::RegisterObjectLoader("NiScreenLODData", NiScreenLODData::CreateObject);
        FUN_00a64900(&DAT_0109ea78, NiScreenElements_CreateObject);
        FUN_00a64900(&DAT_0109ebd4, CreateBA87920Object);
        FUN_00a64900(&DAT_0109f044, NiScreenTexture_CreateObject);
        NiStream::RegisterObjectLoader("NiShadeProperty", NiShadeProperty::CreateObject);
        NiStream::RegisterObjectLoader("NiSkinData", NiSkinData_CreateObject);
        NiStream::RegisterObjectLoader("NiSkinInstance", NiSkinInstance_CreateObject);
        FUN_00a64900(&DAT_0109c808, BSDismemberSkinInstance_CreateObject);
        FUN_00a64900(&DAT_0109e560, NiSkinPartition_CreateObject);
        NiStream::RegisterObjectLoader("NiSortAdjustNode", NiSortAdjustNode::CreateObject);
        NiStream::RegisterObjectLoader("NiSourceTexture", NiSourceTexture::CreateObject);
        NiStream::RegisterObjectLoader("NiSourceCubeMap", CreateNiSourceCubeMap);
        NiStream::RegisterObjectLoader("NiSpecularProperty", NiSpecularProperty::CreateObject);
        FUN_00a64900(&DAT_0109f010, NiSpotLight_CreateObject);
        FUN_00a64900(&DAT_0109cb84, NiStencilProperty_CreateObject);
        FUN_00a64900(&DAT_0109d43c, NiStringExtraData_CreateObject);
        FUN_00a64900(&DAT_0109effc, NiStringsExtraData_CreateObject);
        NiStream::RegisterObjectLoader("NiSwitchNode", NiSwitchNode::CreateObject);
        FUN_00a64900(&DAT_0109efd4, NiSwitchStringExtraData_CreateObject);
        FUN_00a64900(&DAT_0109efc4, NiTextureEffect_CreateObject);
        NiStream::RegisterObjectLoader("NiTexturingProperty", NiTexturingProperty::CreateObject);
        NiStream::RegisterObjectLoader("NiTriShape", NiTriShape::CreateObject);
        FUN_00a64900(&DAT_0109e96c, BSSegmentedTriShape_CreateObject);
        NiStream::RegisterObjectLoader("NiTriShapeData", NiTriShapeData_CreateObject);
        NiStream::RegisterObjectLoader("NiTriShapeDynamicData", NiTriShapeDynamicData_CreateObject);
        NiStream::RegisterObjectLoader("NiTriStrips", NiTriStrips::CreateObject);
        NiStream::RegisterObjectLoader("NiTriStripsData", NiTriStripsData_CreateObject);
        NiStream::RegisterObjectLoader("NiTriStripsDynamicData", NiTriStripsDynamicData_CreateObject);
        FUN_00a64900(&DAT_0109ef98, NiVectorExtraData_CreateObject);
        NiStream::RegisterObjectLoader("NiVertexColorProperty", NiVertexColorProperty::CreateObject);
        FUN_00a64900(&DAT_0109ef30, CreateNiExtraData);
        FUN_00a64900(&DAT_0109ef84, NiScreenSpaceCamera_CreateObject);
        FUN_00a64900(&DAT_0109ef70, NiScreenGeometry_CreateObject);
        FUN_00a64900(&DAT_0109ef58, NiScreenGeometryData_CreateObject);
        FUN_00a64900(&DAT_0109ef48, NiScreenPolygon_CreateObject);
        NiScreenGeometryData__SDMInit();
        FUN_00a62110();
        NiPoint3::InitializePoint3();
        Object_DoNothing();
        NiSingleShaderMaterialLibrary__SDMInit();
        CreateSdmDerived();
        NiProcessorSpecificCode_OptimizeMainEngineForProcessor();
    }
}
