
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiStream.h"
#include "NiShaderRTTI.h"
#include "NiViewerStrings.h"
#include "fnv_startup_scene.h"
#include "fnv_native_nistream.h"
// gamebryo2.2/corelibs/nimain/nigeometry.cpp: NiGeometry, NiAVObject and dependencies (23 functions)

#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiCullingProcess.h"
#include "../../../../include/NiGeometry.h"
#include "../../../../include/NiGeometryData.h"
#include "../../../../include/NiSkinInstance.h"
#include "../../../../include/NiSkinPartition.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiAVObject.h"
#include "../../../../include/NiBound.h"
#include "../../../../include/NiCollisionObject.h"
#include "../../../../include/NiShader.h"
#include "../../../../include/NiPropertyState.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiTransform.h"
#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiRenderer.h"
#include "../../../../include/NiFixedString.h"
#include "../../../../include/NiObjectNET.h"
#include "../../../../include/NiTimeController.h"
#include "../../../../include/NiProperty.h"
#include "NiGeometryWorld.inl"

#include <new>


inline const char* NiRTTI::GetName() const { return m_pcName; }
inline bool NiRTTI::IsExactly(const NiRTTI* type) const { return this == type; }

// The remaining declarations describe dependencies specific to this unit.

class CloningProcess;
#include "../../../../include/RecursiveSpinLock.h"
#include "../../../../include/NiGeometryBound.inl"
class NiController
{
  public:
    virtual void vfn_00();
    virtual void vfn_04();
    virtual void vfn_08();
    virtual void vfn_0c();
    virtual void vfn_10();
    virtual void vfn_14();
    virtual void vfn_18();
    virtual void vfn_1c();
    virtual void vfn_20();
    virtual void vfn_24();
    virtual void vfn_28();
    virtual void vfn_2c();
    virtual void vfn_30();
    virtual void vfn_34();
    virtual void vfn_38();
    virtual void vfn_3c();
    virtual void vfn_40();
    virtual void vfn_44();
    virtual void vfn_48();
    virtual void vfn_4c();
    virtual void vfn_50();
    virtual void vfn_54();
    virtual void vfn_58();
    virtual void vfn_5c();
    virtual void vfn_60();
    virtual void vfn_64();
    virtual void vfn_68();
    virtual void vfn_6c();
    virtual void vfn_70();
    virtual void vfn_74();
    virtual void vfn_78();
    virtual void vfn_7c();
    virtual void vfn_80();
    virtual void vfn_84();
    virtual void vfn_88();
    virtual void vfn_8c();
    virtual void vfn_90();
    virtual void vfn_94();
    virtual void vfn_98();
    virtual void vfn_9c();
    virtual void vfn_a0();
    virtual void vfn_a4();
    virtual void Update();
    char pad[0x2c];
    NiController* next;
};
struct NiGeometryProperties
{
    char pad[12];
    NiPropertyState* state;
};

// @fnv 0x00a7fd90
// pdb: NiGeometry::OnVisible | NiGeometry.obj | debug, upstream name already matches, high
// pdb params: kCuller
void NiGeometry::OnVisible(NiCullingProcess& kCuller)
{
    kCuller.Append(this);
}

// @fnv 0x00a80b50
// pdb: NiGeometry::LinkObject | NiGeometry.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiGeometry::LinkObject(NiStream& kStream)
{
    NiAVObject::LinkObject(kStream);
    m_spModelData = (NiGeometryData*)kStream.GetLoadedObject();
    m_spSkinInstance = static_cast<NiSkinInstance*>(kStream.GetLoadedObject());
}

// @fnv 0x00a80680
// pdb: NiGeometry::~NiGeometry | NiGeometry.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiGeometry::SetModelData
void NiGeometry::ReplaceModelData(NiGeometryData* data)
{
    if (data)
    {
        if (m_spCollisionObject)
        {
            struct State
            {
                float value;
                unsigned char flag0;
                unsigned char flag1;
                unsigned char flag2;
                unsigned char flag3;
                unsigned char flag4;
            } state;
            m_spCollisionObject->Unk25();
            state.value = 0.0f;
            state.flag0 = 0;
            state.flag1 = 0;
            state.flag2 = 0;
            state.flag3 = 0;
            state.flag4 = 0;
            m_spCollisionObject->Unk_24(*(NiUpdateData*)&state);
        }
        m_spModelData = data;
    }
}

// @fnv 0x00a80820
// pdb: NiGeometry::UpdatePropertiesDownward | NiGeometry.obj | retail, call graph (shared callers), high
// pdb params: pkParentState
// pdb locals: kPos
void NiGeometry::UpdatePropertiesDownwardPass(NiPropertyState* pkParentState)
{
    NiAVObject::UpdatePropertiesDownwardPass(pkParentState);
    NiPropertyState::ms_kPropertyLock.Lock(nullptr);
    m_PropertyState = *pkParentState;
    m_PropertyState.ApplyLocalProperties(*this);
    NiPropertyState::ms_kPropertyLock.Unlock();
    SetMaterialNeedsUpdate(true);
}

// @fnv 0x00a80710
void NiGeometry::UpdateWorldBound()
{
    FnvGeometry::UpdateWorldBound(*this, m_spModelData.m_pObject, m_spSkinInstance.m_pObject);
}

// @fnv 0x00a80a10
// pdb: NiGeometry::ProcessClone | NiGeometry.obj | retail, upstream name already matches, high
// pdb params: kCloning
// pdb locals: bCloned, pkClone, pkGeom, pkShader
void NiGeometry::ProcessClone(CloningProcess& kCloning)
{
    NiAVObject::ProcessClone(kCloning);
    NiObject* result = nullptr;
    FindClone(kCloning, result);
    auto* dest = static_cast<NiGeometry*>(result);
    if (auto* skin = m_spSkinInstance.m_pObject)
    {
        if (skin->FindClone(kCloning, result))
            dest->m_spSkinInstance = static_cast<NiSkinInstance*>(result);
        else
        {
            dest->m_spSkinInstance = static_cast<NiSkinInstance*>(skin->MakeClone(kCloning));
            skin->ProcessClone(kCloning);
        }
    }

    if (!m_spShader)
        return;

    if (m_spShader->GetRTTI() == &NiShaderTypes::NiShader)
    {
        // Exact base shaders are copied, not shared. The PC does not copy the initialized byte.
        auto* shader = new NiShader;
        FnvNif::AssignFixedString(shader->m_kName, m_spShader->m_kName);
        shader->m_uiImplementation = m_spShader->m_uiImplementation;
        dest->m_spShader = shader;
    }
    else
    {
        dest->m_spShader = m_spShader;
        m_spShader->SetupGeometry(dest);
        NiPropertyState::ms_kPropertyLock.Lock(nullptr);
        dest->UpdatePropertiesDownwardPass(&m_PropertyState);
        NiPropertyState::ms_kPropertyLock.Unlock();
    }
}

struct NiAccumulator;
struct NiD3DShaderDeclaration;
struct NiDynamicEffectState;
struct NiShader;
struct NiTriShape;
struct NiTriStrips;

// @fnv 0x00a80610
void NiGeometry::RenderImmediate(NiRenderer* pkRenderer)
{
    pkRenderer->m_pkCurrProp = &m_PropertyState;
    // PC reads the next link after the pre-display callback (slot 42).
    for (auto* controller = m_spControllers; controller; controller = controller->m_spNext.m_pObject)
        controller->OnPreDisplay();
}

struct BSStripParticleSystem;
struct NiAccumulator;
struct NiColorA;
struct NiD3DShaderDeclaration;
struct NiDynamicEffectState;
struct NiPSysModifier;
struct NiParticleSystem;
struct NiParticles;
struct NiQuaternion;
struct NiShader;
struct NiTriShape;
struct NiTriStrips;
struct NiUpdateData;

// Stores a pointer to this+0x9C in the renderer and calls the virtual at offset 0xA8 on each node in the linked list at this+0x0C.
// @fnv 0x00a80650
// pdb: NiGeometry::OnlyRenderImmediate | NiGeometry.obj | debug, object-file run extension, low
// pdb params: pkRenderer
void NiGeometry::RenderWithRenderer(NiRenderer* pkRenderer)
{
    pkRenderer->m_pkCurrProp = &m_PropertyState;
    void* pNode = *(void**)((char*)this + 0x0C);
    while (pNode)
    {
        (*(void(__thiscall**)(void*))(*(int*)pNode + 0xA8))(pNode);
        pNode = *(void**)((char*)pNode + 0x30);
    }
}

struct BSResizableTriShape;
struct NiTriBasedGeom;
struct NiTriShape;
struct blob16
{
    char b[16];
};


// Calls FUN_00a5a450, then if the field at offset 0xbc is nonzero sets flags 4 and 2 at 0x30, sets *bSelectiveUpdate true and *bRigid false.
// @fnv 0x00a808f0
// pdb: NiGeometry::SetSelectiveUpdateFlags | NiGeometry.obj | retail, upstream name already matches, high
// pdb params: bSelectiveUpdate, bSelectiveUpdateTransforms, bRigid
void NiGeometry::SetSelectiveUpdateFlags(bool& bSelectiveUpdate, bool bSelectiveUpdateTransforms,
                                                    bool& bRigid)
{
    NiAVObject::SetSelectiveUpdateFlags(bSelectiveUpdate, bSelectiveUpdateTransforms, bRigid);
    if (*(int*)((char*)this + 0xbc) != 0)
    {
        *(unsigned int*)((char*)this + 0x30) |= 4;
        bSelectiveUpdate = true;
        *(unsigned int*)((char*)this + 0x30) |= 2;
        bRigid = false;
    }
}

class BSPackedAdditionalGeometryData;
class BSResizableTriShape;
class Ni2DBuffer;
class NiAccumulator;
class NiColorA;
class NiD3DGeometryGroupManager;
class NiD3DPixelShader;
class NiD3DShaderDeclaration;
class NiD3DVertexShader;
class NiDepthStencilBuffer;
class NiDynamicEffect;
class NiDynamicGeometryGroup;
class NiGeometryBufferData;
class NiLines;
class NiMaterialProperty;
class NiPalette;
class NiParticles;
class NiParticlesData;
class NiPixelData;
class NiPixelFormat;
class NiPoint2;
class NiRenderTargetGroup;
class NiRenderedCubeMap;
class NiRenderedTexture;
class NiScreenTexture;
class NiShader;
class NiSkinData;
class NiSkinInstance;
class NiSkinPartition;
class NiSourceCubeMap;
class NiSourceTexture;
class NiTimeController;
class NiTriBasedGeom;
class NiTriShape;
class NiTriStrips;
class NiUnsharedGeometryGroup;
class NiUpdateData;
namespace fnv_00a80930 {
struct FourComponentFloatVector;
struct GeometryDeviceType;
struct Direct3DDeviceInterface;
struct COMBaseInterface;
struct GeometryRelatedType;
struct NiDX9BufferManager;
struct Direct3DRenderState;
struct Direct3D9RenderSystem;
struct COMUnknownInterface;
struct RenderableGeometry;
struct Direct3D;
struct NiDynamicEffectState;
struct GeometryObject;
struct NiFragmentMaterial;
struct GeometryVertexData;
struct GeometryContainer;
struct GeometryBufferView;
struct LevelOfDetailNode;
struct RendererSupportType;
struct VertexBufferRelatedType;
struct IndexBufferManager;
struct ShaderPassRenderer;
struct ShaderPassRenderContext;
struct GraphicsRenderer;
struct RendererShaderPassContext;
struct NiD3DVertexDeclaration;
struct Direct3DPresentationState;
struct Direct3DRendererState;
struct VertexDeclarationLayout;
struct _D3DPRESENT_PARAMETERS_;
struct Direct3DResourceRecord;
struct _D3DVERTEXELEMENT9;
struct blob4
{
    char b[4];
};
struct blob8
{
    char b[8];
};
struct blob12
{
    char b[12];
};
struct blob16
{
    char b[16];
};

struct TimeCtrlView
{
    virtual void v00();
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual bool IsTargetCtrl();
    char pad[0x2c];
    TimeCtrlView* next;
};
struct SkinView
{
    char pad[0xc];
    void* partition;
};
// Scans the controller list and skin partition, then passes a consistency flag (0x4000 or 0) to the object at offset 0xb8.
// @fnv 0x00a80930
// pdb: NiGeometry::CalculateConsistency | NiGeometry.obj | retail, upstream name already matches, high
// pdb params: bTool
// pdb locals: eConsistency, pkController, pkSkin, pkRenderer
} // namespace fnv_00a80930

void NiGeometry::CalculateConsistency(bool bTool)
{
    int eConsistency = 0x4000;
    fnv_00a80930::TimeCtrlView* pkController = *(fnv_00a80930::TimeCtrlView**)((char*)this + 0xc);
    while (pkController)
    {
        if (pkController->IsTargetCtrl())
        {
            eConsistency = 0;
            break;
        }
        pkController = pkController->next;
    }
    fnv_00a80930::SkinView* pkSkin = *(fnv_00a80930::SkinView**)((char*)this + 0xbc);
    if (pkSkin)
    {
        if (bTool)
        {
            if (!pkSkin->partition)
                eConsistency = 0;
        }
        else if (!pkSkin->partition)
        {
            eConsistency = 0;
        }
        else
        {
            NiRenderer* pkRenderer = NiRenderer::ms_pRenderer;
            if (pkRenderer && !((*(unsigned int(__thiscall**)(NiRenderer*))(*(char**)pkRenderer + 0xa0))(pkRenderer) & 2))
                eConsistency = 0;
        }
    }
    m_spModelData->SetDataConsistency(static_cast<NiGeometryData::Consistency>(eConsistency));
}


// Registers the model data and skin instance after registering the geometry.
// @fnv 0x00a80430
// pdb: NiGeometry::RegisterStreamables | NiGeometry.obj | retail, upstream name already matches, high
// pdb params: kStream
bool NiGeometry::RegisterStreamables(NiStream& kStream)
{
    if (!NiAVObject::RegisterStreamables(kStream))
        return false;
    m_spModelData.m_pObject->RegisterStreamables(kStream);
    NiObject* pSecondRegObj = (NiObject*)m_spSkinInstance.m_pObject;
    if (pSecondRegObj)
        pSecondRegObj->RegisterStreamables(kStream);
    return true;
}

#include "NiGeometryRTTI.inl"

// @fnv 0x00a80530
const NiRTTI* NiGeometry::GetRTTI() const
{
    return &NiGeometryTypes::NiGeometry;
}

// @fnv 0x00a809b0
// pdb: NiGeometry::PurgeRendererData | NiGeometry.obj | retail, upstream name already matches, high
// pdb params: apkRenderer
// pdb locals: pkRenderer
void NiGeometry::PurgeRendererData(NiRenderer* apkRenderer)
{
    NiAVObject::PurgeRendererData(apkRenderer);
    (*(void(__thiscall**)(NiRenderer*, void*))(*(char**)apkRenderer + 0xf0))(
        apkRenderer, *(void**)((char*)this + 0xb8));
    void* p = *(void**)((char*)this + 0xbc);
    if (p)
    {
        (*(void(__thiscall**)(NiRenderer*, void*))(*(char**)apkRenderer + 0x104))(apkRenderer, p);
        (*(void(__thiscall**)(NiRenderer*, void*))(*(char**)apkRenderer + 0x100))(
            apkRenderer, *(void**)((char*)*(void**)((char*)this + 0xbc) + 0xc));
    }
}

// @fnv 0x00a7ff60
// pdb: NiGeometry::CalculateNormals | NiGeometry.obj | debug, upstream name already matches, high

void NiGeometry::CalculateNormals()
{
    m_spModelData.m_pObject->CalculateNormals();
}


// @fnv 0x00a80470
// pdb: NiGeometry::IsEqual | NiGeometry.obj | retail, upstream name already matches, high
// pdb params: pkObject
// pdb locals: pkGeom
bool NiGeometry::IsEqual(NiObject* pkObject) const
{
    NiGeometry* apData = (NiGeometry*)pkObject;
    if (!NiAVObject::IsEqual(pkObject))
        return false;

    const NiObject* thisBC = (const NiObject*)m_spSkinInstance.m_pObject;
    const NiObject* argBC = (const NiObject*)apData->m_spSkinInstance.m_pObject;

    bool argIsNull = (argBC == 0);
    bool bThisBCNull = (thisBC == 0);
    if (bThisBCNull != argIsNull)
        return false;

    if (thisBC != 0)
    {
        if (!thisBC->IsEqual((NiObject*)argBC))
            return false;
    }

    const NiObject* pThisB8 = (const NiObject*)m_spModelData.m_pObject;
    const NiObject* other = (const NiObject*)apData->m_spModelData.m_pObject;
    bool bResult = pThisB8->IsEqual((NiObject*)other);
    return bResult;
}

// @fnv 0x00a80e70
// pdb: NiGeometry::GetViewerStrings | NiGeometry.obj | retail, string-set bridge, high
// pdb params: pkStrings
void NiGeometry::GetViewerStrings(NiViewerStringsArray* pkStrings)
{
    NiAVObject::GetViewerStrings(pkStrings);
    AppendViewerString(*pkStrings, NiViewerStrings_NiGetViewerString_Title(NiGeometryTypes::NiGeometry.m_pcName));
    AppendViewerString(*pkStrings, NiGetViewerString_00a7d5a0("GeomData", static_cast<NiGeometryData*>(m_spModelData)));
    if (m_spShader)
        AppendViewerString(*pkStrings, NiGetViewerString_00a7d5e0("shader", m_spShader->GetRTTI()->m_pcName));
    const NiSkinInstance* skin = m_spSkinInstance.m_pObject;
    if (skin && skin->m_pkSkinMeshPartition.m_pObject)
    {
        const auto* partition = static_cast<const NiSkinPartition*>(skin->m_pkSkinMeshPartition.m_pObject);
        AppendViewerString(*pkStrings, NiGetViewerString_00a7d510("skin partitions", partition->m_uiPartitions));
    }
}

#include "NiGeometryStream.inl"

// @fnv 0x00a80bf0
void NiGeometry::LoadBinary(NiStream& stream)
{
    NiAVObject::LoadBinary(stream);
    FnvGeometry::ReadGeometryPayload(stream);
}

// @fnv 0x00a80db0
void NiGeometry::SaveBinary(NiStream& stream)
{
    NiAVObject::SaveBinary(stream);
    FnvGeometry::WriteGeometryPayload(stream, m_spModelData.m_pObject, m_spSkinInstance.m_pObject);
}

// @fnv 0x00a7fdc0
// src: XBOX_PDB 0x00a7fdc0
// pdb: NiGeometry::PostLinkObject | NiGeometry.obj | debug, upstream name already matches, high
// pdb params: kStream
void NiGeometry::PostLinkObject(NiStream& kStream)
{
    NiObjectNET::PostLinkObject(kStream);
}

// @fnv 0x00a80400
void NiGeometry::CopyMemberData(NiGeometry* dest, CloningProcess* process)
{
    dest->ReplaceModelData(m_spModelData.m_pObject);
    NiAVObject::CopyMembers_00a5ac90(dest, *process);
}

// @fnv 0x00a804e0
NiGeometry::NiGeometry(NiGeometryData* data) : m_spModelData(data), m_spShader(nullptr) {}

// @fnv 0x00a80540
NiGeometry::NiGeometry() : m_spShader(nullptr) {}

// @fnv 0x00a80580
// PC releases the model before the skin, then destroys the property state.
// ReplaceModelData ignores null, so only clear the owning pointer here.
NiGeometry::~NiGeometry()
{
    m_spModelData = static_cast<NiGeometryData*>(nullptr);
}

#include "NiGeometryTransform.inl"

// Updates the vertices, normals, and model bound using the supplied transform.
// @fnv 0x00a7ff70
// pdb: NiGeometry::ApplyTransform | NiGeometry.obj | retail, upstream name already matches, high
// pdb params: kMat, kTrn, bOnLeft
// pdb locals: pkNormal, pkVertex, i, usVertices, kM1, kT1, kInvM1, kInvMat
void NiGeometry::ApplyTransform(const NiMatrix3& kMat, const NiPoint3& kTrn, bool bOnLeft)
{
    FnvGeometry::ApplyTransform(*m_spModelData.m_pObject, m_kLocal, kMat, kTrn, bOnLeft);
}
