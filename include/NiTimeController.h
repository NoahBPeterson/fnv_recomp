#pragma once

#include "NiObject.h"
#include "NiAVObject.h"
#include "NiSceneTypes.h"

class NiObjectNET;
class NiUpdateData;
class NiStreamR;
class NiControllerSequence;
class NiInterpControllerTriple;

char* __cdecl NiTimeController_GetViewerString(const char* prefix, int cycleType);

// pdb: class NiTimeController, size 0x34, bases: NiObject, 11 members
class NiTimeController : public NiObject
{
public:
    enum AnimType
    {
        APP_TIME,
        APP_INIT
    };

    enum CycleType
    {
        LOOP,
        REVERSE,
        CLAMP,
        MAX_CYCLE_TYPES
    };

    enum
    {
        ANIMTYPE_MASK = 0x0001,
        CYCLETYPE_MASK = 0x0006,
        ACTIVE_MASK = 0x0008,
        DIRECTION_MASK = 0x0010,
        MANAGERCONTROLLED_MASK = 0x0020,
        COMPUTESCALEDTIME_MASK = 0x0040,
        FORCEUDPATE_MASK = 0x0080
    };

    NiTimeController();
    virtual ~NiTimeController();
    const NiRTTI* GetRTTI() const override;
    virtual void LoadBinary(NiStream& kStream);
    virtual void LinkObject(NiStream& stream);
    virtual bool RegisterStreamables(NiStream& stream);
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    virtual void ProcessClone(CloningProcess& process);
    void CopyMemberData(NiTimeController* dest, CloningProcess& process);

    virtual void Start(float time);
    virtual void Stop();
    virtual void Update(NiUpdateData& update);
    virtual void SetTarget(NiObjectNET* target);
    // PC slot 39 returns a byte without arguments. Only transform-driving subclasses override it.
    virtual bool IsTransformController() const { return false; }
    virtual bool IsGeometryController() const { return false; } // PC slot 40, 0047C850
    virtual float ComputeScaledTime(float time);
    virtual void OnPreDisplay() {} // PC slot 42, 00A29680 returns immediately.
    virtual bool IsStreamable() const { return true; } // PC slot 43, 008D0360
    // Slot 44 is pure on the PC base. Different subclasses accept different
    // targets, even when several share the folded AVObject test at 00a302a0.
    virtual bool TargetIsRequiredType() const = 0;

    bool HasAVObjectTarget() const
    {
        return m_pkTarget && m_pkTarget->IsKindOfType(&FnvStartup::NiAVObjectRTTI);
    }

    // PC A5C661 and A6D750 filter the saved link, not the registered chain.
    static NiTimeController* FirstStreamable(NiTimeController* current)
    {
        while (current && !current->IsStreamable())
            current = current->m_spNext.m_pObject;
        return current;
    }

    void SetFrequency(float frequency);
    float GetFrequency() const;
    void SetSequenceTime(float phase);
    float GetPhase() const;
    void SetBeginKeyTime(float time);
    float GetBeginKeyTime() const;
    void SetEndKeyTime(float time);
    float GetEndKeyTime() const;
    bool IsVertexController() const;
    bool IsTransformInterpolator() const;
    void ResetControllerState();
    void ResetControllerState() const;
    void ResetModifierData();
    void SetGeometry(void* geometry);
    bool Unk_27();
    void SetForceUpdate(bool force);
    void SetComputeScaledTime(bool bComputeScaledTime);
    bool GetManagerControlled() const;
    NiTimeController* GetNext() const;
    void bhkBlendController_ClearKeys();
    void AddKey(const NiInterpControllerTriple& arKey);
    void EvaluateAndApplyOutput(float& parameter);
    void Update(float time);
    void Update(const NiUpdateData& update);
    static void __cdecl UpdateControllersForTarget(NiObjectNET* pkObj);
    template <class Target>
    static void __cdecl UpdateControllersForTarget(Target* target);

    NiControllerSequence* NiControllerManager_GetSequenceByName(const NiFixedString& name);
    bool __thiscall DontDoUpdate(float value);

    union
    {
        unsigned short m_uiObjectFlags;
        unsigned short flags;
    };
    union
    {
        unsigned char unk0A[2];
        unsigned short unk0a;
    };
    union
    {
        float m_fFrequency;
        float frequency;
    };
    union
    {
        float m_fPhase;
        float phase;
    };
    union
    {
        float m_fLoKeyTime;
        float startTime;
    };
    union
    {
        float m_fHiKeyTime;
        float stopTime;
    };
    float m_fStartTime;
    float m_fLastTime;
    float m_fWeightedLastTime; // src: XBOX_RETAIL_PDB +0x24 (old: m_fWeightAdjustedLastTime)
    float m_fScaledTime; // src: XBOX_RETAIL_PDB +0x28 (old: m_fControllerTime)
    NiObjectNET* m_pkTarget;
    NiPointer<NiTimeController> m_spNext; // src: XBOX_RETAIL_PDB +0x30 (old: m_spNextController)
};
