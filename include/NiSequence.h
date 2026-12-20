#pragma once

#include "NiLayoutCheck.h"
#include "NiObject.h"
#include "NiPointer.h"
#include "NiTObjectArray.h"
#include "NiTPrimitiveArray.h"

class NiTextKeyExtraData;
class NiTransformController;

// PC 01098454: NiObject with parallel name/controller slots, not a controller sequence.
class NiSequence : public NiObject
{
public:
    NiSequence(const char* name = nullptr, unsigned initial = 12, unsigned grow = 12);
    ~NiSequence() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    static NiObject* CreateObject();
    static NiSequence* ConvertSequence(NiStream& stream, unsigned index, const char* name);
    static void CreateFromKFFile(NiStream& stream, unsigned index, NiPointer<NiSequence>& result, const char* name);
    static void CreateFromKFFile(const char* path, unsigned index, NiPointer<NiSequence>& result, const char* name);
    static const NiRTTI ms_RTTI;

    void SetName(const char* name);
    void SetTextKeyData(NiTextKeyExtraData* keys);
    unsigned AddNameControllerPair(const char* name, NiTransformController* controller);

    char* m_pcName;
    NiTPrimitiveArray<char*> m_kStringArray;
    NiTObjectArray<NiPointer<NiTransformController>> m_kControllers;
    NiPointer<NiTextKeyExtraData> m_spTextKeyData;
    unsigned m_uiSequenceValue;
};

FNV_NI_LAYOUT_CHECK(SequenceSize, sizeof(NiSequence), 0x34, 0x58);
FNV_NI_LAYOUT_CHECK(SequenceName, offsetof(NiSequence, m_pcName), 8, 0x10);
FNV_NI_LAYOUT_CHECK(SequenceNames, offsetof(NiSequence, m_kStringArray), 0xc, 0x18);
FNV_NI_LAYOUT_CHECK(SequenceControllers, offsetof(NiSequence, m_kControllers), 0x1c, 0x30);
FNV_NI_LAYOUT_CHECK(SequenceTextKey, offsetof(NiSequence, m_spTextKeyData), 0x2c, 0x48);
FNV_NI_LAYOUT_CHECK(SequenceValue, offsetof(NiSequence, m_uiSequenceValue), 0x30, 0x50);
