#pragma once

// Borrowed descriptor view. Keep the unverified requirement and array
// metadata opaque; A9FFD0 reads +44, not the neighboring word at +42.
class NiShaderLibraryDesc
{
public:
    unsigned GetShaderCount() const;
    void* GetShaderDesc(unsigned index) const;

    unsigned char m_opaqueRequirements[0x38];
    void* m_arrayTable;
    void** m_ppShaders;
    unsigned char m_opaqueSizes[4];
    unsigned short m_usShaderCount;
    unsigned char m_opaqueTail[2];
};
