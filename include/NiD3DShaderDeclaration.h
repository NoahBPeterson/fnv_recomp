#pragma once

#include "NiShaderDeclaration.h"
#include "NiSkinPartition.h"

class NiDX9Renderer;
class NiDX9VertexBufferManager;
struct IDirect3DDevice9;
class NiD3DShaderDeclaration__ShaderRegisterStream;
class NiGeometryData;
class NiSkinInstance;
class NiVBChip;
struct IDirect3DVertexDeclaration9;

// pdb: class NiD3DShaderDeclaration, size 0x2c, bases: NiShaderDeclaration, 9 members
class NiD3DShaderDeclaration : public NiShaderDeclaration
{
public:
    class ShaderStreamInfo;

    NiD3DShaderDeclaration();
    virtual ~NiD3DShaderDeclaration();
    NiD3DShaderDeclaration& operator=(const NiD3DShaderDeclaration&);

    // PC 0x010ee7cc. SetEntry and RemoveEntry remain abstract on this base.
    virtual bool SetEntryAlt(unsigned int, unsigned int, unsigned int,
                             ShaderParameter, ShaderParameterType, ShaderParameterUsage,
                             unsigned int, ShaderParameterTesselator) = 0;
    virtual bool SetFloatValues(unsigned int, unsigned int, float*);
    virtual bool ClearAllEntries(unsigned int) = 0;
    virtual unsigned int GetVertexStride(unsigned int) = 0;
    virtual void SetSoftwareVertexProcessing(bool);
    virtual bool GetSoftwareVertexProcessing();
    virtual NiVBChip* CreateVertexBufferChip(NiGeometryData*, NiSkinInstance*,
                                             NiSkinPartition::Partition*, unsigned int,
                                             NiVBChip*, unsigned int, char*, bool, unsigned int) = 0;
    virtual bool GenerateVertexParameters(IDirect3DVertexDeclaration9**, unsigned int*) = 0;
    virtual IDirect3DVertexDeclaration9* GetD3DDeclaration();

    void Finalize();

    NiDX9Renderer* m_pkRenderer; // +0x8, borrowed
    NiDX9VertexBufferManager* m_pkVBManager; // +0xc, renderer-owned
    IDirect3DDevice9* m_pkD3DDevice; // +0x10, retained
    unsigned int m_uiDeclSize; // src: XBOX_RETAIL_PDB +0x14 (old: m_uiVertexElementCount)
    unsigned int m_uiCurrDeclIndex; // src: XBOX_RETAIL_PDB +0x18 (old: m_uiBufferStride)
    unsigned int m_uiMaxStreamEntryCount; // src: XBOX_RETAIL_PDB +0x1c (old: m_uiShaderRegisterCount)
    unsigned int m_uiStreamCount; // src: XBOX_RETAIL_PDB +0x20 (old: m_uiRegisterStreamCount)
    NiD3DShaderDeclaration__ShaderRegisterStream* m_pkStreamEntries; // src: XBOX_RETAIL_PDB +0x24 (old: m_pShaderRegisterStream)
    bool m_bModified; // src: XBOX_RETAIL_PDB +0x28 (old: m_bHasChanges)
    unsigned char layoutPadding29[3];

protected:
    bool Initialize(NiDX9Renderer*, unsigned int maxEntries, unsigned int streamCount);
};
