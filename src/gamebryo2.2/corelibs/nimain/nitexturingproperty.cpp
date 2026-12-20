// This unit is also home to the pixel-backed constructor and functions
// from other classes. The scene library only needs the property core.
#include "../../../../include/NiTexturingProperty.inl"
#include "../../../../include/NiSourceTexture.h"
#include "../../../../include/NiDX92DBufferData.h"

// @fnv 0x00a6abb0
NiTexturingProperty::NiTexturingProperty(NiPixelData* pixels, const NiFixedString& name,
                                         const NiTexture::TextureFormatPreferences& prefs)
    : m_uFlags(0), m_kMaps(9, 1), m_pkShaderMaps(nullptr)
{
    NiSourceTexture* texture = NiSourceTexture::Create(pixels, name.m_kHandle, prefs);
    m_kMaps.SetAt(0, new Map(texture, 0, WRAP_S_WRAP_T, FILTER_BILERP, nullptr));
    for (unsigned int i = 1; i < 9; ++i)
        m_kMaps.SetAt(i, nullptr);
    SetApplyMode(APPLY_MODULATE);
}

bool __fastcall VisitSkinGraphLinks(void* pThis, int, NiStream& kStream);

// @fnv 0x00a6c680
// src: XBOX_PDB 0x00a6c680
// pdb: BSDismemberSkinInstance::RegisterStreamables | BSDismemberSkinInstance.obj | retail, upstream name already matches, high
// pdb params: kStream
bool __fastcall BSDismemberSkinInstance_RegisterStreamables(void* pThis, int edx, NiStream& kStream)
{
    if (!VisitSkinGraphLinks(pThis, edx, kStream))
        return false;
    return true;
}

struct Elem4
{
    unsigned char a;
    unsigned char b;
    unsigned short c;
};
struct EqObj
{
    bool FUN_00a864d0(EqObj*);
    unsigned int m_auiShapeKeys[13];
    unsigned int m_uiCount;
    Elem4* m_pElems;
};
// Returns true if the base comparison passes, the counts match, and every element's a, b and c fields are equal.
// @fnv 0x00a6c6a0
// src: XBOX_PDB 0x00a6c6a0
// pdb: BSDismemberSkinInstance::IsEqual | BSDismemberSkinInstance.obj | retail, upstream name already matches, high
// pdb params: pkObject
// pdb locals: pinstance, ui
bool __fastcall BSDismemberSkinInstance_IsEqual(EqObj* self, int, EqObj* other)
{
    if (!self->FUN_00a864d0(other))
        return false;
    if (self->m_uiCount != other->m_uiCount)
        return false;
    for (unsigned int i = 0; i < self->m_uiCount; i++)
    {
        const Elem4& x = other->m_pElems[i];
        const Elem4& y = self->m_pElems[i];
        if (y.a != x.a || y.b != x.b || y.c != x.c)
            return false;
    }
    return true;
}

#include "../../../../include/NiStringCompare.h"
inline bool MapNameEqual(const char* a, const char* b)
{
    if (a == b)
        return true;
    if (!b || !a)
        return false;
    return NiStricmp(a, b) == 0;
}
// Searches the ten texture map handles for one matching pkName and, on a match, stores its index in puiID and returns true.
// @fnv 0x00a69d80
// pdb: NiTexturingProperty::Map::~Map | NiTexturingProperty.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiTexturingProperty::GetMapIDFromName
bool FindTextureMapIndexByName(NiFixedString* pkName, unsigned int* puiID)
{
    for (unsigned int i = 0; i < 10; i++)
    {
        if (MapNameEqual(NiTexturingProperty::ms_kTextureMapNames[i].m_kHandle, pkName->m_kHandle))
        {
            *puiID = i;
            return true;
        }
    }
    return false;
}

// NiDX92DBufferData::ms_apkCurrentBuffer and ms_uiNumBuffers.
extern void* DAT_0126f580[];
extern int DAT_0126f594;
struct FakeVT
{
    void* _p[37];
    long(__stdcall* SetRenderTarget)(void*, unsigned int, void*);
};
struct FakeDev
{
    FakeVT* vt;
};
// Makes the MSAA surface, else the surface, render target uiTarget of the device unless it already is.
// @fnv 0x00e7cd50
bool NiDX92DBufferData::SetRenderTarget(IDirect3DDevice9* pkD3DDevice9, unsigned int uiTarget)
{
    void* pDev = pkD3DDevice9;
    void* pSurface = m_pkSurface;
    if (pSurface)
    {
        if (uiTarget > (unsigned int)DAT_0126f594)
            return false;
        if (m_pkMSAASurface)
            pSurface = m_pkMSAASurface;
        if (pSurface != DAT_0126f580[uiTarget])
        {
            long hr = ((FakeDev*)pDev)->vt->SetRenderTarget(pDev, uiTarget, pSurface);
            if (hr < 0)
                return false;
            DAT_0126f580[uiTarget] = pSurface;
        }
        return true;
    }
    return false;
}
