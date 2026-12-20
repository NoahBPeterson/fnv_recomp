#pragma once

#include "NiProperty.h"

template<class T> class NiPointer;

// pdb: class NiShadeProperty, size 0x20, bases: NiProperty, 2 members
class NiShadeProperty : public NiProperty
{
  public:
    enum NiProperty::Type GetType() const override { return SHADE; }

    NiShadeProperty();
    ~NiShadeProperty() override;
    static const NiRTTI ms_RTTI;

    virtual const NiRTTI* GetRTTI() const;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    virtual void GetViewerStrings(NiViewerStringsArray* pkStrings);

    void CopyMemberData(NiShadeProperty* property, CloningProcess* cloning);
    void CopyMemberData(NiShadeProperty* property, CloningProcess& cloning);

    void SetField(unsigned short value, unsigned short mask, unsigned short shift);
    unsigned short GetField(unsigned short mask, unsigned short shift);
    void SetBit(bool value, unsigned short mask);
    bool GetBit(unsigned short mask);
    void SetSmooth(bool smooth);
    bool GetSmooth();
    bool IsEqualFast(void* property);
    bool IsEqualFast(const NiShadeProperty& property);
    int Type();
    int GetShaderType();
    int GetShaderPropertyType();
    int FUN_00441110();
    void SaveToStream(NiStream& stream);
    void SetTexture(int slot, int index, void* texture);
    NiShadeProperty& operator=(const NiShadeProperty& property);

    static NiObject* CreateObject();
    static NiPointer<NiShadeProperty> ms_pDefaultProperty;
    static NiShadeProperty* GetDefault();
    static void InitializePoint3();
    static void ShutdownPoint3();

    unsigned short m_uFlags;
    unsigned char _pad1A[2];
    int iShaderPropertyType;
};

void NiShadeProperty__SDMInit();
void NiShadeProperty__SDMShutdown();
