#pragma once

#include "NiPSysModifierCtlr.h"
#include "NiTPrimitiveSet_float_.h"

class NiBoolInterpolator;
class NiFloatInterpolator;

// pdb: class NiPSysEmitterCtlr, size 0x5c, bases: NiPSysModifierCtlr, 5 members
class NiPSysEmitterCtlr : public NiPSysModifierCtlr
{
public:
    NiPSysEmitterCtlr();
    NiPSysEmitterCtlr(const char* name) throw();
    virtual ~NiPSysEmitterCtlr();
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    virtual void LoadBinary(NiStream& kStream);
    virtual void LinkObject(NiStream& kStream);
    virtual void ProcessClone(CloningProcess& kCloning);
    virtual NiObject* MakeClone(CloningProcess& kCloning);
    void Update(NiUpdateData& update) override;
    unsigned short GetTargetCount() const override;
    const char* GetTargetName(unsigned short index) const override;
    using NiSingleInterpController::GetTargetIndex;
    unsigned short GetTargetIndex(const char* id) const override;
    NiInterpolator* GetInterpolator(unsigned short index) const override;
    void SetInterpolator(NiInterpolator* interpolator, unsigned short index) override;
    void AdvanceControllerTime() override;
    void SetActiveTimeRange(float startTime, float endTime) override;
    NiInterpolator* GetInterpolatorAtIndex(unsigned short index) override;
    NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                             bool accumulateAnimations, float threshold, unsigned char size) override;
    bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const override;
    virtual void vf60();

    NiFloatInterpolator* GetBirthRateInterpolator();
    NiBoolInterpolator* GetActiveInterpolator();
    void EmitParticles(float time, float current, float last, float start, float stop, float rate);

    void CopyMemberData(NiPSysEmitterCtlr* destination, CloningProcess& process);
    void BSPSysMultiTargetEmitterCtlr_CopyMembers(NiPSysEmitterCtlr* destination, void* process);
    NiPSysEmitterCtlr* BSPSysMultiTargetEmitterCtlr_CreateClone(void* process);

    NiPointer<NiInterpolator> m_spEmitterActiveInterpolator; // src: XBOX_RETAIL_PDB +0x40 (old: m_spVisibilityInterpolator)
    NiInterpolator* m_pkLastBirthRateInterpolator; // src: XBOX_RETAIL_PDB +0x44 (old: m_pEmitterActiveInterpolator)
    float m_fLastScaledTime; // src: XBOX_RETAIL_PDB +0x48 (old: m_fScaledLastTime)
    bool m_bLastActive; // src: XBOX_RETAIL_PDB +0x4c (old: m_bIsInitialized)
    unsigned char layoutPadding4D[3];
    NiTPrimitiveSet_float_ m_kParticleAges; // src: XBOX_RETAIL_PDB +0x50 (old: m_kBirthRateKeys)

private:
    static const char* const ms_pcBirthRate;
    static const char* const ms_pcEmitterActive;
};
