#include "NiStream.h"
#include "NiBinaryStream.h"
#include "NiCollisionData.h"
#include "NiOBBRoot.h"
#include "NiGeometry.h"
#include "NiGeometryData.h"
#include "NiGeometryRTTI.h"
#include "NiTriBasedGeom.h"
#include "NiProcessorSpecificCode.h"
#include <new>
#include "NiTriShapeData.h"
#include "NiCollisionDataStream.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "MemoryManagerGlobals.h"
#include <cstring>

// In-class bodies of the former Point stand-in.
__forceinline NiPoint3::NiPoint3(float px, float py, float pz) : x(px), y(py), z(pz)
{}
inline NiPoint3 NiPoint3::operator-() const
{
    return NiPoint3(-x, -y, -z);
}
__forceinline NiPoint3 NiPoint3::operator*(float scalar) const
{
    return NiPoint3(scalar * x, scalar * y, scalar * z);
}
__forceinline NiPoint3 NiPoint3::operator/(float scalar) const
{
    float inverse = 1.0f / scalar;
    return NiPoint3(x * inverse, y * inverse, z * inverse);
}
inline bool NiPoint3::operator==(const NiPoint3& other) const
{
    return other.x == x && other.y == y && other.z == z;
}

// @fnv 0x00fc76b0
const NiRTTI NiCollisionData::ms_RTTI("NiCollisionData", &NiCollisionObject::ms_RTTI);

// @fnv 0x00eacd20
const NiRTTI* NiCollisionData::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00ead090
NiObject* NiCollisionData::CreateObject()
{
    return new NiCollisionData;
}

void* __cdecl _NiMalloc_00aa1070(unsigned int size);
int __cdecl NiSprintf(char*, unsigned int, const char*, ...);

// Allocates a string sized from pcPrefix and formats it as "<pcPrefix> = <mode name>" based on eMode, returning the buffer.
// @fnv 0x00eacef0
// src: XBOX_PDB 0x00eacef0
// pdb: NiCollisionData::GetViewerString | NiCollisionData.obj | retail, string-set bridge, high
// pdb params: pcPrefix, eMode
// pdb locals: pString, uiLen
char* __stdcall NiCollisionData_GetViewerString(const char* pcPrefix, unsigned int eMode)
{
    char* pString;
    unsigned int uiBufferSize;

    uiBufferSize = strlen(pcPrefix) + 0x11;
    pString = (char*)_NiMalloc_00aa1070(uiBufferSize);
    switch (eMode)
    {
    case 0:
        NiSprintf(pString, uiBufferSize, "%s = USE_OBB", pcPrefix);
        break;
    case 1:
        NiSprintf(pString, uiBufferSize, "%s = USE_TRI", pcPrefix);
        break;
    case 2:
        NiSprintf(pString, uiBufferSize, "%s = USE_ABV", pcPrefix);
        break;
    case 3:
        NiSprintf(pString, uiBufferSize, "%s = NOTEST", pcPrefix);
        break;
    case 4:
        NiSprintf(pString, uiBufferSize, "%s = USE_NIBOUND", pcPrefix);
        break;
    default:
        NiSprintf(pString, uiBufferSize, "%s = UNKNOWN!!!", pcPrefix);
        break;
    }
    return pString;
}

// @fnv 0x00eacd30
// src: XBOX_PDB 0x00eacd30
NiPoint3 NiCollisionData::GetVelocity()
{
    return NiPoint3::ZERO;
}

// @fnv 0x00eace50
// src: XBOX_RETAIL_PDB 0x00eace50
// pdb: NiCollisionData::SetModelSpaceABV | NiCollisionData.obj | retail, object-file gap fill, high
// pdb params: pkBV
void NiCollisionData::SetModelSpaceABV(NiBoundingVolume* pkBV)
{
    if (m_pkModelABV)
        delete m_pkModelABV;
    if (m_pkWorldABV)
        delete m_pkWorldABV;
    m_pkModelABV = pkBV;
    if (pkBV)
    {
        m_pkWorldABV = pkBV->v6();
        if (m_pkSceneObject)
            m_pkWorldABV->v5(m_pkModelABV, &m_pkSceneObject->m_kWorld);
    }
    else
    {
        m_pkWorldABV = 0;
    }
}

// @fnv 0x00eaceb0
// pdb: NiCollisionData::Initialize | NiCollisionData.obj | retail, object-file gap fill, high
// pdb params: pkData
// pdb locals: puiArray, uiCreateABVFromStream, pkBV
void NiCollisionData::Initialize(void* source)
{
    // EACEB0 expects four words. This is not the legacy embedded AV packet.
    struct InitData
    {
        NiAVObject* owner;
        int propagation;
        unsigned createVolume;
        NiStream* stream;
    };
    const auto& data = *static_cast<const InitData*>(source);
    SetSceneObject(data.owner);
    m_ePropagationMode = data.propagation;
    if (data.createVolume)
        SetModelSpaceABV(NiBoundingVolume::CreateFromStream(*data.stream));
}

// @fnv 0x00ead0b0
void* NiCollisionData::DestroyIfFlagged(unsigned int auiFlags)
{
    this->~NiCollisionData();
    if (auiFlags & 1)
        NiMemObject::operator delete(this, sizeof(NiCollisionData));
    return this;
}

// @fnv 0x00ead610
void NiCollisionData::CloneCollisionData(NiCollisionData* pkDest, CloningProcess& kCloning)
{
    NiObject::CopyMemberData(pkDest, kCloning);
    pkDest->m_ePropagationMode = m_ePropagationMode;
    pkDest->m_eCollisionMode = m_eCollisionMode;
    if (m_pkModelABV)
        pkDest->SetModelSpaceABV(m_pkModelABV->Clone());
    if (m_pkOBBRoot)
    {
        if (!pkDest->m_pkWorldVertex)
        {
            pkDest->CreateWorldVertices();
            pkDest->UpdateWorldVertices();
        }
        pkDest->CreateTriData(1);
    }
}

#if !defined(_WIN64)
static_assert(offsetof(NiGeometryData, m_ucKeepFlags) == 0x38, "PC collision geometry flags");
static_assert(offsetof(NiGeometryData, m_usVertices) == 0x08 &&
              offsetof(NiGeometryData, m_pkVertex) == 0x20 &&
              offsetof(NiTriBasedGeomData, m_usTriangles) == 0x40 &&
              offsetof(NiTriShapeData, m_pusTriList) == 0x48, "PC collision triangle data");
#endif

// PC tests the virtual result, but reads the model from the owner itself.
static void ApplyCollisionKeepFlags(NiAVObject* owner, int mode)
{
    if (!owner || !owner->IsGeometry())
        return;
    auto* model = static_cast<NiGeometry*>(owner)->m_spModelData.m_pObject;
    if (model)
        NiCollisionStream::KeepGeometry(model->m_ucKeepFlags, mode);
}

// @fnv 0x00ead330
void NiCollisionData::SetSceneObject(NiAVObject* owner)
{
    NiCollisionObject::SetSceneObject(owner);
    ApplyCollisionKeepFlags(m_pkSceneObject, m_eCollisionMode);
}

// @fnv 0x00ead760
void NiCollisionData::LinkObject(NiStream& stream)
{
    NiCollisionObject::LinkObject(stream);
    if (NiCollisionStream::NeedsLinkFlags(stream.m_uiNifFileVersion))
        ApplyCollisionKeepFlags(m_pkSceneObject, m_eCollisionMode);
}

// @fnv 0x00ead870
void NiCollisionData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiCollisionObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AddViewerStrings(strings);
}

// @fnv 0x00eacd00
// src: XBOX_PDB 0x00eacd00
// pdb: NiCollisionData::RegisterStreamables | NiCollisionData.obj | retail, upstream name already matches, high
// pdb params: kStream
bool NiCollisionData::RegisterStreamables(NiStream& stream)
{
    return NiCollisionObject::RegisterStreamables(stream);
}

// Initialize the base, zero collision buffers and copy the default velocities.
// @fnv 0x00eacd60
// pdb: NiCollisionData::NiCollisionData | NiCollisionData.obj | retail, upstream name already matches, high
// pdb params: pkSceneObject
NiCollisionData::NiCollisionData() : NiCollisionObject(nullptr)
{
    m_pkWorldVertex = 0;
    m_pkWorldNormal = 0;
    m_bWorldVerticesNeedUpdate = 0;
    m_bWorldNormalsNeedUpdate = 0;
    m_kLocalVelocity = NiPoint3::ZERO;
    m_kWorldVelocity = NiPoint3::ZERO;
    m_usNumTriangles = 0;
    m_pkModelABV = 0;
    m_pkWorldABV = 0;
    m_pkOBBRoot = 0;
    m_pfnCollideCallback = 0;
    m_pvCollideCallbackData = 0;
    m_bAuxCallbacks = 0;
    m_ePropagationMode = 2;
    m_eCollisionMode = 3;

}

// @fnv 0x00eacde0
// src: XBOX_RETAIL_PDB 0x00eacde0
// pdb: NiCollisionData::~NiCollisionData | NiCollisionData.obj | retail, object-file gap fill, high
NiCollisionData::~NiCollisionData()
{
    g_memoryManager.Deallocate(m_pkWorldVertex);
    g_memoryManager.Deallocate(m_pkWorldNormal);
    if (m_pkModelABV != 0)
    {
        delete m_pkModelABV;
    }
    if (m_pkWorldABV != 0)
    {
        delete m_pkWorldABV;
    }
    delete m_pkOBBRoot;
    m_pkOBBRoot = nullptr;
}

// @fnv 0x00ead250
// src: XBOX_PDB 0x00ead250
// pdb: NiCollisionData::UpdateWorldVertices | NiCollisionData.obj | retail, upstream name already matches, high
// pdb locals: pkGeom
void NiCollisionData::UpdateWorldVertices()
{
    NiGeometry* geometry = m_pkSceneObject ? m_pkSceneObject->IsGeometry() : nullptr;
    if (!geometry || !m_pkWorldVertex || !m_bWorldVerticesNeedUpdate)
        return;

    auto* model = geometry->m_spModelData.m_pObject;
    auto* vertices = model->m_pkVertex;
    // PC 0x00ead286 dispatches slot 36, not the stored allocation count.
    const unsigned short count = model->GetActiveVertexCount();
    NiProcessorSpecificCode::TransformPoints(count, vertices, m_pkWorldVertex, &geometry->m_kWorld);
    m_bWorldVerticesNeedUpdate = false;
}

// @fnv 0x00ead2b0
// pdb: NiCollisionData::IsEqual | NiCollisionData.obj | retail, upstream name already matches, high
// pdb params: pkObject
// pdb locals: pkCD
bool NiCollisionData::IsEqual(NiObject* pkObject) const
{
    if (!NiCollisionObject::IsEqual(pkObject) || !pkObject)
        return false;
    const NiRTTI* type = pkObject->GetRTTI();
    while (type && type != &ms_RTTI)
        type = type->m_pkBaseRTTI;
    if (!type)
        return false;
    const auto* other = static_cast<NiCollisionData*>(pkObject);
    if (other->m_eCollisionMode != m_eCollisionMode || other->m_ePropagationMode != m_ePropagationMode)
        return false;
    if (!other->m_pkModelABV || !m_pkModelABV)
        return other->m_pkModelABV == m_pkModelABV;
    const int otherType = other->m_pkModelABV->F3();
    return otherType == m_pkModelABV->F3();
}

void __cdecl _NiFree_00aa10f0(void* memory);


inline bool IsKindOfHelper(const NiRTTI& rtti, NiObject* obj)
{
    if (obj)
    {
        for (const NiRTTI* r = obj->GetRTTI(); r; r = r->m_pkBaseRTTI)
        {
            if (r == &rtti)
                return true;
        }
    }
    return false;
}

// Builds m_pCollisionObject from the scene object's triangle or triangle-strip geometry, creating world normals first if needed.
// @fnv 0x00ead380
// pdb: NiCollisionData::CreateOBB | NiCollisionData.obj | retail, object-file run extension, low
// pdb params: iBinSize
// pdb locals: pkShape, j, pTriList, uiUsedTriangles, uiTriangles, pkStrips, i
void NiCollisionData::CreateTriData(int iParam)
{
    if (m_pkSceneObject && IsKindOfHelper(NiGeometryTypes::NiTriShape, m_pkSceneObject))
    {
        if (m_pkOBBRoot)
            return;
        if (!m_pkWorldVertex)
        {
            CreateWorldVertices();
            UpdateWorldVertices();
        }
        auto* geometry = static_cast<NiGeometry*>(m_pkSceneObject);
        auto* shape = static_cast<NiTriShapeData*>(geometry->m_spModelData.m_pObject);
        m_pkOBBRoot = new NiOBBRoot(shape->m_usTriangles, shape->GetTriangleList(), shape->m_pkVertex,
                                  m_pkWorldVertex, iParam);
    }
    else if (m_pkSceneObject && IsKindOfHelper(NiGeometryTypes::NiTriStrips, m_pkSceneObject))
    {
        if (m_pkOBBRoot)
            return;
        if (!m_pkWorldVertex)
        {
            CreateWorldVertices();
            UpdateWorldVertices();
        }
        auto* geometry = static_cast<NiGeometry*>(m_pkSceneObject);
        auto getStrips = [geometry] {
            return static_cast<NiTriBasedGeomData*>(geometry->m_spModelData.m_pObject);
        };
        unsigned int uiTriangleCount = 0;
        unsigned int uiTriangles = getStrips()->m_usTriangles;
        unsigned short* pusTriList = (unsigned short*)_NiMalloc_00aa1070(uiTriangles * 3 * sizeof(unsigned short));
        unsigned short* p = pusTriList;
        for (unsigned int i = 0; i < uiTriangles; i++)
        {
            getStrips()->GetTriangleIndices(static_cast<unsigned short>(i), p, p + 1, p + 2);
            if (p[0] != p[1] && p[0] != p[2] && p[1] != p[2])
            {
                p += 3;
                uiTriangleCount++;
            }
        }
        m_pkOBBRoot = new NiOBBRoot(static_cast<unsigned short>(uiTriangleCount), pusTriList, getStrips()->m_pkVertex,
                                  m_pkWorldVertex, iParam);
        _NiFree_00aa10f0(pusTriList);
    }
}

// @fnv 0x00ead550
void NiCollisionData::UpdateCollideState(unsigned version, unsigned)
{
    if (!NiCollisionStream::ConvertLegacy(version, m_ePropagationMode, m_eCollisionMode, m_pkModelABV != nullptr))
        return;
    if (m_eCollisionMode == 0)
        ApplyCollisionKeepFlags(m_pkSceneObject, m_eCollisionMode);
    else if (m_pkSceneObject)
        m_pkSceneObject->IsGeometry();
}

// @fnv 0x00ead670
void NiCollisionData::LoadBinary(NiStream& stream)
{
    NiCollisionObject::LoadBinary(stream);
    if (NiCollisionStream::ReadModes(stream, m_ePropagationMode, m_eCollisionMode))
    {
        m_pkModelABV = NiBoundingVolume::CreateFromStream(stream);
        m_pkWorldABV = m_pkModelABV->v6();
    }
}

// @fnv 0x00ead7b0
// pdb: NiCollisionData::SaveBinary | NiCollisionData.obj | retail, object-file run extension, low
// pdb params: kStream
void NiCollisionData::SaveBinary(NiStream& stream)
{
    NiCollisionObject::SaveBinary(stream);
    NiCollisionStream::WriteModes(stream, m_ePropagationMode, m_eCollisionMode, m_pkModelABV != nullptr);
    if (m_pkModelABV)
        m_pkModelABV->SaveBinary(stream);
}

// @fnv 0x00eada20
// pdb: NiCollisionData::CreateClone | NiCollisionData.obj | retail, object-file run extension, low
// pdb params: kCloning
// pdb locals: pkObject
NiObject* NiCollisionData::MakeClone(CloningProcess& arg)
{
    auto* result = new NiCollisionData;
    CloneCollisionData(result, arg);
    return result;
}

// PC 0126FAB0: the parent-velocity policy is initially clear.
bool NiCollisionData::ms_bUpdateWorldVelocity;

__forceinline NiPoint3 AddVelocity(const NiPoint3& kA, const NiPoint3& kB)
{
    NiPoint3 kResult;
    kResult.x = kA.x + kB.x;
    kResult.y = kA.y + kB.y;
    kResult.z = kA.z + kB.z;
    return kResult;
}

__declspec(noinline) NiAVObject* __stdcall FindCollisionParent(NiAVObject* pkObj)
{
    if (pkObj == 0)
        return 0;
    do
    {
        pkObj = (NiAVObject*)pkObj->m_pkParent;
        if (pkObj == 0)
            return 0;
    } while (pkObj->m_spCollisionObject.m_pObject == 0);
    return pkObj;
}

// @fnv 0x00ead0f0
// pdb: NiCollisionData::UpdateWorldData | NiCollisionData.obj | debug, object-file run extension, low
// pdb params: UpdateData
// pdb locals: pkParent, pkParentData, pkAncestorWithCD
void NiCollisionData::Unk_24(NiUpdateData& arData)
{
    if (m_pkModelABV)
    {
        m_pkWorldABV->v5(m_pkModelABV, &m_pkSceneObject->m_kWorld);
    }
    if (ms_bUpdateWorldVelocity)
    {
        NiAVObject* pkParent = (NiAVObject*)m_pkSceneObject->m_pkParent;
        if (pkParent)
        {
            NiCollisionData* pkData = 0;
            if (m_pkSceneObject)
            {
                NiAVObject* pkNode = (NiAVObject*)m_pkSceneObject->m_pkParent;
                if (pkNode)
                {
                    if (pkNode->m_spCollisionObject.m_pObject == 0)
                        pkNode = FindCollisionParent(pkNode);
                    if (pkNode)
                        pkData = (NiCollisionData*)pkNode->m_spCollisionObject.m_pObject;
                }
            }
            if (pkData)
            {
                m_kWorldVelocity =
                    AddVelocity(pkData->m_kWorldVelocity, pkParent->m_kWorld.m_Rotate * m_kLocalVelocity);
            }
            else
            {
                m_kWorldVelocity = pkParent->m_kWorld.m_Rotate * m_kLocalVelocity;
            }
        }
        else
        {
            m_kWorldVelocity = m_kLocalVelocity;
        }
    }
    m_bWorldNormalsNeedUpdate = m_bWorldVerticesNeedUpdate = true;
}

char* __stdcall FormatName(const char* pcPrefix, int eMode);

// Appends viewer strings for propagation/collision modes, the ABV model and local/world velocities to pkStrings.
// @fnv 0x00ead8d0
// pdb: NiCollisionData::AddViewerStrings | NiCollisionData.obj | retail, string-set bridge, high
// pdb params: pkStrings
void NiCollisionData::AddViewerStrings(NiViewerStringsArray* strings)
{
    NiCollisionObject::AddViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, FormatName("m_ePropagationMode", m_ePropagationMode));
    AppendViewerString(*strings, NiCollisionData_GetViewerString("m_eCollisionMode", m_eCollisionMode));
    if (m_pkModelABV)
        m_pkModelABV->AddViewerStrings("m_pkModelABV->Type", reinterpret_cast<NiTPrimitiveArray<char*>*>(strings));
    AppendViewerString(*strings, m_kLocalVelocity.GetViewerString_00a59af0("m_kLocalVelocity"));
    AppendViewerString(*strings, m_kWorldVelocity.GetViewerString_00a59af0("m_kWorldVelocity"));
}

// Obtains a buffer sized from name length and formats name into it using the mode-selected format string.
// @fnv 0x00eacfd0
// pdb: NiCollisionData::GetViewerString | NiCollisionData.obj | retail, string-set bridge, high
// pdb params: pcPrefix, eMode
// pdb locals: pString, uiLen
char* __stdcall FormatName(const char* pcPrefix, int eMode)
{
    unsigned int len = strlen(pcPrefix);
    char* buf = (char*)_NiMalloc_00aa1070(len + 0x20);
    switch (eMode)
    {
    case 0:
        NiSprintf(buf, len + 0x20, "%s = PROPAGATE_ON_SUCCESS", pcPrefix);
        break;
    case 1:
        NiSprintf(buf, len + 0x20, "%s = PROPAGATE_ON_FAILURE", pcPrefix);
        break;
    case 2:
        NiSprintf(buf, len + 0x20, "%s = PROPAGATE_ALWAYS", pcPrefix);
        break;
    case 3:
        NiSprintf(buf, len + 0x20, "%s = PROPAGATE_NEVER", pcPrefix);
        break;
    default:
        NiSprintf(buf, len + 0x20, "%s = UNKNOWN!!!", pcPrefix);
        break;
    }
    return buf;
}

// @fnv 0x00ead1e0
// src: XBOX_PDB 0x00ead1e0
// pdb: NiCollisionData::CreateWorldVertices | NiCollisionData.obj | retail, upstream name already matches, high
// pdb locals: pkGeom
void NiCollisionData::CreateWorldVertices()
{
    auto* geometry = m_pkSceneObject ? m_pkSceneObject->IsTriBasedGeometry() : nullptr;
    if (!geometry || m_pkWorldVertex)
        return;
    const unsigned short count = geometry->m_spModelData.m_pObject->m_usVertices;
    if (!count)
        return;

    m_usNumVertices = count;
    void* buffer = g_memoryManager.Allocate(count * sizeof(NiPoint3));
    m_pkWorldVertex = buffer ? ::new (buffer) NiPoint3[count] : nullptr;
    m_bWorldVerticesNeedUpdate = true;
    m_usNumTriangles = static_cast<NiTriBasedGeomData*>(geometry->m_spModelData.m_pObject)->m_usTriangles;
}
