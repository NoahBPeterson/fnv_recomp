#pragma once
#include "NiTObjectArray.h"

#include "NiShaderConstantMap.h"
#include "NiAVObject.h"
#include "NiSkinPartition.h"
#include "NiShaderConstantMapEntry.h"

class NiD3DShaderProgram;
class Direct3DDeviceInterface;
class GraphicsRenderer;
class ShaderPassRenderer;
class NiGeometry;
class NiSkinInstance;
class NiGeometryBufferData;
struct Program;
struct Skin;
struct Properties;
struct Effects;

// pdb: class NiD3DShaderConstantMap, size 0x44, bases: NiShaderConstantMap, 8 members
class NiD3DShaderConstantMap : public NiShaderConstantMap
{
public:
    NiD3DShaderConstantMap(GraphicsRenderer*, unsigned int);
    NiD3DShaderConstantMap(GraphicsRenderer*, NiGPUProgram__ProgramType);
    NiD3DShaderConstantMap(void*, int);
    NiD3DShaderConstantMap(unsigned int, unsigned int);
    virtual ~NiD3DShaderConstantMap();

    virtual unsigned int vfn_28();
    virtual unsigned int vfn_2c();
    virtual unsigned int vfn_30();
    virtual unsigned int vfn_34();
    virtual unsigned int vfn_38();
    virtual unsigned int vfn_3c();
    virtual unsigned int vfn_40();
    virtual unsigned int vfn_44();
    virtual unsigned int vfn_48();
    virtual unsigned int vfn_4c();
    virtual unsigned int vfn_50();
    virtual unsigned int vfn_54();
    virtual unsigned int vfn_58();
    virtual unsigned int vfn_5c();
    virtual unsigned int vfn_60();
    virtual unsigned int vfn_64();
    virtual unsigned int AddConstant8(const char*, unsigned int, unsigned int, const char*,
                                      unsigned int, unsigned int, const void*, bool);
    virtual unsigned int RemoveEntry(const char* name);
    // PC 010EF544 +70/+74: different names prevent MSVC from reversing an overload group.
    virtual NiShaderConstantMapEntry* GetEntry(const char* name);
    virtual NiShaderConstantMapEntry* GetEntryAtIndex(unsigned int index);
    virtual unsigned int ConfigureShaderConstantMap(
        NiD3DShaderProgram*, NiGeometry*, const NiSkinInstance*, const NiSkinPartition::Partition*,
        NiGeometryBufferData*, const NiPropertyState*, const NiDynamicEffectState*,
        const NiTransform&, const NiBound&, unsigned int, bool);
    virtual unsigned int LookupSequenceByKey(const char* name);
    virtual int vfn_80(NiShaderConstantMapEntry*);
    virtual unsigned int vfn_84();
    virtual unsigned int vfn_88();
    virtual unsigned int vfn_8c(
        NiD3DShaderProgram*, NiShaderConstantMapEntry*, NiGeometry*, const NiSkinInstance*,
        const NiSkinPartition::Partition*, NiGeometryBufferData*, const NiPropertyState*,
        const NiDynamicEffectState*, const NiTransform&, const NiBound&, unsigned int);
    virtual unsigned int vfn_90(NiD3DShaderProgram*, NiShaderConstantMapEntry*, unsigned int);
    virtual unsigned int vfn_94(
        NiD3DShaderProgram*, NiShaderConstantMapEntry*, NiGeometry*, const NiSkinInstance*,
        const NiSkinPartition::Partition*, NiGeometryBufferData*, const NiPropertyState*,
        const NiDynamicEffectState*, const NiTransform&, const NiBound&, unsigned int, bool, NiExtraData*);
    virtual unsigned int vfn_98(NiD3DShaderProgram*, NiShaderConstantMapEntry*, unsigned int);
    virtual unsigned int vfn_9c(
        NiD3DShaderProgram*, NiShaderConstantMapEntry*, NiGeometry*, const NiSkinInstance*,
        const NiPropertyState*, const NiDynamicEffectState*, const NiTransform&, const NiBound&, unsigned int);
    virtual unsigned int vfn_a0();
    virtual unsigned int vfn_a4(
        NiD3DShaderProgram*, NiShaderConstantMapEntry*, NiGeometry*, const NiSkinInstance*,
        const NiSkinPartition::Partition*, NiGeometryBufferData*, const NiPropertyState*,
        const NiDynamicEffectState*, const NiTransform&, const NiBound&, unsigned int);

    void IncRefCount();
    void DecRefCount();
    void* __thiscall Destroy(unsigned int);
    NiD3DShaderConstantMap& operator=(const NiD3DShaderConstantMap&);

    unsigned int AddConstant(const char*, unsigned int, unsigned int, unsigned int, unsigned int,
                             const char*, unsigned int, unsigned int, const void*, bool);
    unsigned int AddConstant10(const char*, unsigned int, unsigned int, unsigned int, unsigned int,
                               const char*, unsigned int, unsigned int, const void*, bool);
    unsigned int AddEntry(const char*, unsigned int, unsigned int, unsigned int, unsigned int,
                          const char*, unsigned int, unsigned int, const void*, bool);
    unsigned int AddEntry(const char*, unsigned int, unsigned int, unsigned int, unsigned int,
                          const char*, unsigned int, unsigned int, void*, bool);
    void Add(const char*, unsigned int, unsigned int, unsigned int, unsigned int,
             const char*, unsigned int, unsigned int, void*, unsigned int);
    unsigned int ConfigureShaderConstantMap(
        NiD3DShaderProgram*, NiGeometry*, const NiSkinInstance*, const void*, NiGeometryBufferData*,
        const NiPropertyState*, const void*, const NiTransform&, const NiBound&, unsigned int, bool);
    void NiD3DShaderConstantMap_SetD3DRenderer(unsigned int);
    void ResetShaderConstantMap() override;
    void Update();
    unsigned int NiD3DShaderConstantMap_SetDefinedConstant(
        Program*, NiShaderConstantMapEntry*, NiAVObject*, Skin*, NiSkinPartition::Partition*,
        void*, Properties*, Effects*, const void*, const void*, unsigned int);

    NiTObjectArray<NiPointer<NiShaderConstantMapEntry> > m_aspEntries; // src: XBOX_RETAIL_PDB +0xc (old: m_kEntries)
    NiTObjectArray<NiPointer<NiShaderConstantMapEntry> > m_aspDefinedEntries; // src: XBOX_RETAIL_PDB +0x1c (old: m_kDefinedEntries)
    bool m_bModified; // src: XBOX_RETAIL_PDB +0x2c (old: m_bHasChanges)
    unsigned char layoutPadding2D[3];
    NiD3DShaderProgram* m_pkLastShaderProgram; // src: XBOX_RETAIL_PDB +0x30 (old: m_pShaderProgram)
    unsigned int m_eLastError; // src: XBOX_RETAIL_PDB +0x34 (old: m_uiErrorCode)
    Direct3DDeviceInterface* m_pkD3DDevice; // src: XBOX_RETAIL_PDB +0x38 (old: m_pD3DDevice)
    GraphicsRenderer* m_pkD3DRenderer; // src: XBOX_RETAIL_PDB +0x3c (old: m_pShaderObject)
    ShaderPassRenderer* m_pkD3DRenderState; // src: XBOX_RETAIL_PDB +0x40 (old: m_pRenderState)
};
