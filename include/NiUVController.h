#pragma once

#include "NiTimeController.h"
#include "NiUVData.h"
#include "NiAnimationKey.h"


// pdb: class NiUVController, size 0x50, bases: NiTimeController, 7 members
class NiUVController : public NiTimeController
{
public:
    bool TargetIsRequiredType() const override;
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiUVController();
    ~NiUVController() override;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& process) override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void Update(NiUpdateData& update) override;
    void SetTarget(NiObjectNET* target) override;
    bool IsGeometryController() const override { return true; }
    void OnPreDisplay() override;


    const unsigned char* GetUOffsetKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const;
    const unsigned char* GetVOffsetKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const;
    const unsigned char* GetUTilingKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const;
    const unsigned char* GetVTilingKeys(unsigned int& count, NiAnimationKey::KeyType& type, unsigned char& stride) const;
    void __thiscall AssignRefObj(NiUVData* data);
    void __thiscall ResetKeyTimeExtrema();

    unsigned int m_uiLastUOffsetIdx; // src: XBOX_RETAIL_PDB +0x34 (old: m_uiLastIdx0)
    unsigned int m_uiLastUTilingIdx; // src: XBOX_RETAIL_PDB +0x38 (old: m_uiLastIdx1)
    unsigned int m_uiLastVOffsetIdx; // src: XBOX_RETAIL_PDB +0x3c (old: m_uiLastIdx2)
    unsigned int m_uiLastVTilingIdx; // src: XBOX_RETAIL_PDB +0x40 (old: m_uiLastIdx3)
    unsigned short m_usTextureSet; // src: XBOX_RETAIL_PDB +0x44 (old: m_usValue)
    unsigned short unk46;
    NiPointer<NiUVData> m_spUVData; // src: XBOX_RETAIL_PDB +0x48 (old: m_pData)
    bool m_bChanged;
};
