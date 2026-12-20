#pragma once

#if defined(_M_X64)
#pragma pack(push, 8)
#endif

#include "NiObject.h"
#include "NiFixedString.h"

class NiTimeController;
class NiExtraData;

namespace fx
{
    struct NiFixedString;
}

// pdb: class NiObjectNET, size 0x18, bases: NiObject, 5 members
class NiObjectNET : public NiObject
{
  public:
    enum CopyType
    {
        COPY_NONE = 0,
        COPY_EXACT = 1,
        COPY_UNIQUE = 2,
    };

    NiObjectNET();
    ~NiObjectNET() override;
    const NiRTTI* GetRTTI() const override;
    bool RegisterStreamables(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject* other) const override;
    virtual void LoadBinary(NiStream& stream);
    virtual void LinkObject(NiStream& stream);
    void PostLinkObject(NiStream& stream) override;
    virtual void ProcessClone(CloningProcess& kCloning);
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    bool InsertExtraData(NiExtraData* extra);
    bool AddExtraData(const NiFixedString& key, NiExtraData* extra);
    bool AddExtraData(NiExtraData* extra);
    NiPointer<NiExtraData> FindExtraData(const NiFixedString& key);
    void DeleteExtraData(unsigned short usExtraDataIndex);
    bool RemoveExtraData(const NiFixedString& key);
    void RemoveAllExtraData();
    bool SetExtraDataSize(unsigned short usSize);
    NiExtraData* GetExtraData(const NiFixedString& key);
    void IncRefCount();
    void DecRefCount();
    void PrependController(NiTimeController* pkControl);
    NiTimeController* GetControllers() const;
    void SetControllers(NiTimeController* controller);
    void RemoveController(NiTimeController* controller);
    void SetName(const NiFixedString& name);
    void SetName(const fx::NiFixedString& name);
    unsigned int GetNumChildren();
    void CopyMemberData(NiObjectNET* object, CloningProcess& process);

    void SetField_00439360(unsigned short, unsigned int, unsigned int);
    void NiStencilProperty_SetStencilFunction(unsigned short);
    void NiStencilProperty_SetStencilPassZFailAction(unsigned short);
    void NiStencilProperty_SetDrawMode(unsigned short);
    void NiStencilProperty_SetStencilFailAction(unsigned short);
    void RemoveAllControllers();
    bool RemoveExtraDataAt(unsigned short);

    NiFixedString m_kName;
    NiTimeController* m_spControllers;
    NiExtraData** m_ppkExtra;
    unsigned short m_usExtraDataSize;
    unsigned short m_usMaxSize;
};
#if defined(_M_X64)
#pragma pack(pop)
#endif
