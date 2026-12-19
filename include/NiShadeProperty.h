#pragma once

#include "NiProperty.h"

// pdb: class NiShadeProperty, size 0x20, bases: NiProperty, 2 members
class NiShadeProperty : public NiProperty
{
  public:
    NiShadeProperty();
    virtual ~NiShadeProperty();
    static const NiRTTI ms_RTTI;

    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& cloning);
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    virtual bool IsEqual(NiObject* object) const;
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
    NiObject* CreateClone_00a81480(CloningProcess& cloning);
    bool NiCullingProperty_IsEqual(NiObject* object);
    void SaveToStream(NiStream& stream);
    void* Destroy(unsigned int flags);
    void SetTexture(int slot, int index, void* texture);
    NiShadeProperty& operator=(const NiShadeProperty& property);

    static NiObject* CreateObject();
#ifndef __clang__   // declared, never defined or called; clang takes it for an override of NiProperty::GetType
    static int GetType();
#endif
    static NiShadeProperty* GetDefault();
    static void InitializePoint3();
    static void ShutdownPoint3();

    unsigned short m_uFlags;
    unsigned char _pad1A[2];
    int iShaderPropertyType;
};
