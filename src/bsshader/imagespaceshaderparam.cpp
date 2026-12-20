#define FNV64_NITARRAY_INLINE_BODIES
#define FNV64_NIPOINTER_INLINE_BODIES
#include <cstring>
#include "NiRefObject_inline.h"

#include "imagespaceshaderparam_decls.h"
#include "imagespaceshaderparam_types_NiD3DShaderConstantMap.h"
#include "imagespaceshaderparam_types_ImageSpaceShaderParam.h"
#include "../../include/NiTexture.h"
#include "../../include/NiTMapStorage.inl"
#include "fnv_native_tes_array.inl"

// The derived declarations hide NiRefObject's members. The PC smart-pointer
// destructors use its atomic decrement and virtual DeleteThis slot.
inline void NiD3DShaderConstantMap::IncRefCount() { NiRefObject::IncRefCount(); }
inline void NiD3DShaderConstantMap::DecRefCount() { NiRefObject::DecRefCount(); }
inline void NiTexture::IncRefCount() { NiRefObject::IncRefCount(); }
inline void NiTexture::DecRefCount() { NiRefObject::DecRefCount(); }

// The texture array owns smart pointers. Unlike the primitive arrays its
// storage needs array construction and reverse destruction (00B8A94A).
template <>
NiPointer<NiTexture>* NiTNewInterface<NiPointer<NiTexture>>::Allocate(unsigned count)
{
    return new NiPointer<NiTexture>[count];
}

template <>
void NiTNewInterface<NiPointer<NiTexture>>::Deallocate(NiPointer<NiTexture>* items)
{
    delete[] items;
}

// @fnv 0x004eba20
ImageSpaceEffectParam::ImageSpaceEffectParam()
    : m_kTextureTypes(0, 1), m_kFilterModes(0, 1)
{}

// @fnv 0x004eba90
ImageSpaceEffectParam::~ImageSpaceEffectParam() = default;

// @fnv 0x00b8a9e0
ImageSpaceShaderParam::ImageSpaceShaderParam()
    : m_eShaderFilterMode(NiTexturingProperty::FILTER_NEAREST),
      m_eClearFlags(NiRenderer::CLEAR_NONE),
      m_eTextureClampMode(0.0f, 0.0f, 0.0f, 0.0f),
      m_pfVertexShaderConstants(nullptr), m_iVertexShaderConstantCount(0),
      m_pfPixelShaderConstants(nullptr), m_iPixelShaderConstantCount(0),
      m_kShaderTextures(0, 1), m_kTextureFilterModes(0, 1), m_kRenderStateMap(37)
{
    std::memset(m_bTextureFlags, 0, sizeof(m_bTextureFlags));
}

// @fnv 0x00b8a8e0
ImageSpaceShaderParam::~ImageSpaceShaderParam()
{
    ClearConstantGroups();
}

// Releases and reallocates the vertex and pixel constant arrays, then registers them with two new NiD3DShaderConstantMap objects.
// @fnv 0x00b8ab10
// pdb: ImageSpaceShaderParam::InitConstantMap | ImageSpaceShaderParam.obj | retail, string-set bridge, high
// pdb params: aiVSize, aiPSize
// pdb locals: uiConstantFlags
void ImageSpaceShaderParam::AllocateShaderConstants(int aiVSize, int aiPSize)
{
    ClearConstantGroups();
    m_pVertexShaderConstantMap = new NiD3DShaderConstantMap(g_pkRenderer, 0u);
    m_pPixelShaderConstantMap = new NiD3DShaderConstantMap(g_pkRenderer, 2u);
    m_iVertexShaderConstantCount = aiVSize + 3;
    if (m_iVertexShaderConstantCount > 0)
    {
        if (m_pfVertexShaderConstants)
            g_memoryManager.Deallocate(m_pfVertexShaderConstants);
        m_pfVertexShaderConstants =
            reinterpret_cast<float*>(new ImageSpaceShaderParamFloat[m_iVertexShaderConstantCount * 4]);
        m_pVertexShaderConstantMap.m_pObject->SetConstant(
            "Constant Group", 0x10000000, 0, 0, m_iVertexShaderConstantCount, "", m_iVertexShaderConstantCount * 16, 4,
            m_pfVertexShaderConstants, false);
    }
    m_iPixelShaderConstantCount = aiPSize;
    if (m_iPixelShaderConstantCount > 0)
    {
        if (m_pfPixelShaderConstants)
            g_memoryManager.Deallocate(m_pfPixelShaderConstants);
        m_pfPixelShaderConstants =
            reinterpret_cast<float*>(new ImageSpaceShaderParamFloat[m_iPixelShaderConstantCount * 4]);
        m_pPixelShaderConstantMap.m_pObject->SetConstant(
            "Constant Group", 0x10000000, 0, 0, m_iPixelShaderConstantCount, "", m_iPixelShaderConstantCount * 16, 4,
            m_pfPixelShaderConstants, false);
    }
}

// Writes the four floats x, y, z and w into the float array at the given index times four.
// @fnv 0x00b8a790
void ImageSpaceShaderParam::SetShaderConstantVector4(int index, float x, float y, float z, float w)
{
    index *= 4;
    m_pfPixelShaderConstants[index] = x;
    m_pfPixelShaderConstants[index + 1] = y;
    m_pfPixelShaderConstants[index + 2] = z;
    m_pfPixelShaderConstants[index + 3] = w;
}

// @fnv 0x00b8a8d0
// pdb: ImageSpaceShaderParam::SetRenderState | ImageSpaceShaderParam.obj | debug, upstream name already matches, high
// pdb params: auiState, auiValue
void ImageSpaceShaderParam::SetRenderState(unsigned int auiState, unsigned int auiValue)
{
    m_kRenderStateMap.SetAt(auiState, auiValue);
}

// Releases the object references and deallocates the two buffers, clearing each pointer to null.
// @fnv 0x00b8a7e0
// src: COMMUNITY 0x00b8a7e0
// pdb: ImageSpaceShaderParam::ClearConstantMap | ImageSpaceShaderParam.obj | retail, call graph, medium
void ImageSpaceShaderParam::ClearConstantGroups()
{
    if (m_pVertexShaderConstantMap.m_pObject)
    {
        reinterpret_cast<NiRefObject*>(m_pVertexShaderConstantMap.m_pObject)->DecRefCount();
        m_pVertexShaderConstantMap.m_pObject = 0;
    }
    if (m_pPixelShaderConstantMap.m_pObject)
    {
        reinterpret_cast<NiRefObject*>(m_pPixelShaderConstantMap.m_pObject)->DecRefCount();
        m_pPixelShaderConstantMap.m_pObject = 0;
    }
    if (m_pfVertexShaderConstants)
    {
        g_memoryManager.Deallocate(m_pfVertexShaderConstants);
        m_pfVertexShaderConstants = 0;
    }
    if (m_pfPixelShaderConstants)
    {
        g_memoryManager.Deallocate(m_pfPixelShaderConstants);
        m_pfPixelShaderConstants = 0;
    }
}

// The starting slot is in vectors, but the length is in bytes.
// @fnv 0x00b8a8b0
void ImageSpaceShaderParam::CopyParamData(int index, const float* data, unsigned int byteCount)
{
    std::memmove(m_pfPixelShaderConstants + index * 4, data, byteCount);
}

// @fnv 0x00b8a7c0
// src: COMMUNITY 0x00b8a7c0
void ImageSpaceShaderParam::SetBlurClearMode()
{
    m_eClearFlags = DAT_011f9440 ? NiRenderer::CLEAR_ALL : NiRenderer::CLEAR_NONE;
}

// AllocateShaderConstants reserves the first three vertex rows.
// @fnv 0x00b8a760
void ImageSpaceShaderParam::SetVertexConstantVector4(int index, float x, float y, float z, float w)
{
    float* row = m_pfVertexShaderConstants + (index + 3) * 4;
    row[0] = x;
    row[1] = y;
    row[2] = z;
    row[3] = w;
}

// @fnv 0x00b8a860
void ImageSpaceShaderParam::SetShaderConstantVector4(int index, const float* values)
{
    // Read the entire input before writing: it can overlap the destination.
    SetShaderConstantVector4(index, values[0], values[1], values[2], values[3]);
}

struct ShaderParamOwner_4e30
{
    ImageSpaceShaderParam* pShader;
};

struct PointData_4e30
{
    float x;
    float y;
    float z;
    float radius;
};

struct LightData_4e30
{
    float x;
    float y;
    float z;
    float radius;
    float r;
    float g;
    float b;
    float a;
    float p20;
    float p24;
    float p28;
    float p2C;
};

struct ParamColor_4e30
{
    float r;
    float g;
    float b;
    float a;
};

inline float MaxF_4e30(float a, float b)
{
    return a > b ? a : b;
}

struct ShaderPass_4e30
{
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
    int unk18;
    ShaderParamOwner_4e30* pOwner;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    int unk4C;
    int unk50;
    int unk54;
    bool bUsePoint;
    char unk59;
    char unk5A;
    char unk5B;
    PointData_4e30* pPoint;
    LightData_4e30* apTargetLight;
    int unk64;
    ParamColor_4e30 kColor;

    bool ImageSpaceEffectCinematic_UpdateParams(int pParam);
};

// Sets a shader reference vector and three parameter vectors, using pPoint coordinates for the first when bUsePoint is set.
// @fnv 0x00c04e30
// src: COMMUNITY 0x00c04e30
// pdb: ImageSpaceEffectCinematic::UpdateParams | ImageSpaceEffectCinematic.obj | retail, upstream name already matches, high
// pdb params: pParam
// pdb locals: ffade, pparam, ftint, fbright, fenables
bool ShaderPass_4e30::ImageSpaceEffectCinematic_UpdateParams(int pParam)
{
    ImageSpaceShaderParam* pShader = pOwner->pShader;
    float fRadius;
    float kParam1[4];
    float kParam3[4] = { kColor.r, kColor.g, kColor.b, kColor.a };
    float kParam2[4];
    if (bUsePoint)
    {
        fRadius = MaxF_4e30(pPoint->radius, apTargetLight->radius);
        kParam1[0] = pPoint->x;
        kParam1[1] = pPoint->y;
        kParam1[2] = pPoint->z;
        kParam1[3] = 1.0f;
        kParam3[2] = 1.0f;
        kParam3[3] = 1.0f;
    }
    else
    {
        fRadius = apTargetLight->radius;
        kParam1[0] = apTargetLight->r;
        kParam1[1] = apTargetLight->g;
        kParam1[2] = apTargetLight->b;
        kParam1[3] = apTargetLight->a;
    }
    kParam2[0] = apTargetLight->p20;
    kParam2[1] = apTargetLight->p24;
    kParam2[2] = apTargetLight->p28;
    kParam2[3] = apTargetLight->p2C;
    pShader->SetShaderConstantVector4(0, apTargetLight->x, apTargetLight->y, apTargetLight->z, fRadius);
    pShader->SetShaderConstantVector4(1, kParam1);
    pShader->SetShaderConstantVector4(2, kParam2);
    pShader->SetShaderConstantVector4(3, kParam3);
    return false;
}
