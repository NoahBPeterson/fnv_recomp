#pragma once

#include "NiTimeController.h"
#include "NiUVData.h"
#include "NiAnimationKey.h"

class StrArr;
struct MyStreamWriter;

// pdb: class NiUVController, size 0x50, bases: NiTimeController, 7 members
class NiUVController : public NiTimeController
{
public:
    virtual ~NiUVController();
    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& process);
    virtual void LoadBinary(NiStream& stream);
    virtual void LinkObject(NiStream& stream);
    virtual bool RegisterStreamables(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;
    virtual void GetViewerStrings(NiViewerStringsArray* strings);
    void Update(NiUpdateData& update) override;
    void SetTarget(NiObjectNET* target) override;
    bool IsGeometryController() const override { return true; }
    void OnPreDisplay() override;

    void LinkUVData(NiStream& stream);
    void LinkUVData(void* stream);
    bool __thiscall RegisterStreamables_00a45970(void* stream);
    void GetViewerStrings_00a46150(StrArr* strings);
    void vf24(StrArr* strings);

    const unsigned char* GetUOffsetKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const;
    const unsigned char* GetVOffsetKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const;
    const unsigned char* GetUTilingKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const;
    const unsigned char* GetVTilingKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const;
    void __thiscall AssignRefObj(NiUVData* data);
    void __thiscall ResetKeyTimeExtrema();
    int __thiscall ProcessAndReturnValue_00a45b60();
    void* __thiscall DestroyIfFlagged(unsigned int flags);
    unsigned int* __thiscall CloneUVData(unsigned int flags);
    void WriteToStream(MyStreamWriter* stream);

    unsigned int m_uiLastUOffsetIdx; // src: XBOX_RETAIL_PDB +0x34 (old: m_uiLastIdx0)
    unsigned int m_uiLastUTilingIdx; // src: XBOX_RETAIL_PDB +0x38 (old: m_uiLastIdx1)
    unsigned int m_uiLastVOffsetIdx; // src: XBOX_RETAIL_PDB +0x3c (old: m_uiLastIdx2)
    unsigned int m_uiLastVTilingIdx; // src: XBOX_RETAIL_PDB +0x40 (old: m_uiLastIdx3)
    unsigned short m_usTextureSet; // src: XBOX_RETAIL_PDB +0x44 (old: m_usValue)
    unsigned short unk46;
    NiPointer<NiUVData> m_spUVData; // src: XBOX_RETAIL_PDB +0x48 (old: m_pData)
    bool m_bChanged;
};
