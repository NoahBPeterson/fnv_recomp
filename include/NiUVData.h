#pragma once

#include "NiObject.h"
#include "NiRTTI.h"
#include <cstddef>

// PC 01097f84. UV controllers share the underlying data through NiObject::MakeClone.
class NiUVData : public NiObject
{
public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiUVData();
    ~NiUVData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void ReplaceUOffsetAnim(void* keys, unsigned count, unsigned type);
    void ReplaceVOffsetAnim(void* keys, unsigned count, unsigned type);
    void ReplaceUTilingAnim(void* keys, unsigned count, unsigned type);
    void ReplaceVTilingAnim(void* keys, unsigned count, unsigned type);

    unsigned int m_uiNumUOffsetKeys;
    unsigned char* m_pkUOffsetKeys; // src: XBOX_RETAIL_PDB +0xc (old: m_pUOffsetKeys)
    unsigned int m_eUOffsetType; // src: XBOX_RETAIL_PDB +0x10 (old: m_uiUOffsetKeyStride)
    unsigned int m_uiNumVOffsetKeys;
    unsigned char* m_pkVOffsetKeys; // src: XBOX_RETAIL_PDB +0x18 (old: m_pVOffsetKeys)
    unsigned int m_eVOffsetType; // src: XBOX_RETAIL_PDB +0x1c (old: m_uiVOffsetKeyStride)
    unsigned int m_uiNumUTilingKeys;
    unsigned char* m_pkUTilingKeys; // src: XBOX_RETAIL_PDB +0x24 (old: m_pUTilingKeys)
    unsigned int m_eUTilingType; // src: XBOX_RETAIL_PDB +0x28 (old: m_uiUTilingKeyStride)
    unsigned int m_uiNumVTilingKeys;
    unsigned char* m_pkVTilingKeys; // src: XBOX_RETAIL_PDB +0x30 (old: m_pVTilingKeys)
    unsigned int m_eVTilingType; // src: XBOX_RETAIL_PDB +0x34 (old: m_uiVTilingKeyStride)
    float m_fLastUOffset; // src: XBOX_RETAIL_PDB +0x38 (old: unk38)
    float m_fLastVOffset; // src: XBOX_RETAIL_PDB +0x3c (old: unk3C)
    float m_fLastUTiling; // src: XBOX_RETAIL_PDB +0x40 (old: unk40)
    float m_fLastVTiling; // src: XBOX_RETAIL_PDB +0x44 (old: unk44)
    unsigned char m_ucUOffsetSize; // src: XBOX_RETAIL_PDB +0x48 (old: m_ucByte48)
    unsigned char m_ucVOffsetSize; // src: XBOX_RETAIL_PDB +0x49 (old: m_ucByte49)
    unsigned char m_ucUTilingSize; // src: XBOX_RETAIL_PDB +0x4a (old: m_ucByte4A)
    unsigned char m_ucVTilingSize; // src: XBOX_RETAIL_PDB +0x4b (old: m_ucByte4B)
};

#if defined(_M_IX86)
static_assert(sizeof(NiUVData) == 0x4c && offsetof(NiUVData, m_uiNumUOffsetKeys) == 8 &&
              offsetof(NiUVData, m_uiNumVOffsetKeys) == 0x14 && offsetof(NiUVData, m_uiNumUTilingKeys) == 0x20 &&
              offsetof(NiUVData, m_uiNumVTilingKeys) == 0x2c && offsetof(NiUVData, m_fLastUOffset) == 0x38 &&
              offsetof(NiUVData, m_ucUOffsetSize) == 0x48, "NiUVData Win32 layout");
#endif
