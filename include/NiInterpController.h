#pragma once

#include "NiTimeController.h"
#include "NiFixedString.h"
#include "NiInterpolator.h"

class NiBlendInterpolator;

// pdb: class NiInterpController, size 0x34, bases: NiTimeController, 0 members
class NiInterpController : public NiTimeController
{
public:
    NiInterpController() throw();
    virtual ~NiInterpController() throw();
    const NiRTTI* GetRTTI() const override;

    virtual void LinkObject(NiStream& kStream);
    virtual void LoadBinary(NiStream& kStream);
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    virtual unsigned short GetTargetCount() const = 0;
    virtual const char* GetTargetName(unsigned short index) const = 0;
    // MSVC assigns overloaded virtuals in reverse declaration order:
    // PC slot 47 takes a C string; 48 takes an interned string handle.
    virtual unsigned short GetTargetIndex(const NiFixedString& id) const = 0;
    virtual unsigned short GetTargetIndex(const char* id) const = 0;
    virtual NiInterpolator* GetInterpolator(unsigned short index) const = 0;
    virtual void SetInterpolator(NiInterpolator* interpolator, unsigned short index) = 0;
    virtual void AdvanceControllerTime();
    virtual const char* GetControllerID() const;
    virtual NiInterpolator* GetInterpolatorAtIndex(unsigned short index);
    virtual void SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short index);
    virtual NiBlendInterpolator* GetBlendInterpolator(unsigned short index, bool managerControlled,
                                                     bool accumulateAnimations, float threshold, unsigned char size);
    virtual void SetActiveTimeRange(float startTime, float endTime) = 0;
    virtual bool ControlsTransform(NiInterpolator* interpolator, unsigned short index) const;

    void CopyMemberData(NiInterpController* pkDest, CloningProcess& kCloning);
    void NiMultiTargetTransformController_RemoveNodeRecurse(NiAVObject* object);

    static const unsigned short INVALID_INDEX;
    static const float INVALID_TIME;
};
