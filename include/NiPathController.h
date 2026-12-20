#pragma once

#include "NiTimeController.h"

class NiPosData;
class NiFloatData;
class PositionKeyInterpolator;
class NiMatrix3;

// pdb: class NiPathController, size 0x64, bases: NiTimeController, 12 members
class NiPathController : public NiTimeController
{
public:
    bool TargetIsRequiredType() const override { return HasAVObjectTarget(); }
    static const NiRTTI ms_RTTI;
    bool IsTransformController() const override { return true; }
    NiPathController();
    virtual ~NiPathController();
    const NiRTTI* GetRTTI() const override;
    virtual NiObject* MakeClone(CloningProcess& process);
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    virtual void ProcessClone(CloningProcess& process);
    virtual void Update(NiUpdateData& update);

    NiPathController* CreatePathObject(int value);
    void CopyMembers_00a4b0b0(NiPathController* destination, void* cloning);
    void CopyMembers_00a4b0b0(NiPathController* destination, int cloning);

    NiPoint3 GenPathInterp(unsigned first, unsigned second, float time);
    float PathSpeed(unsigned first, unsigned second, float time);
    float PathLength(unsigned first, unsigned second, float time);
    float GetTotalPathLength();
    void GetPathKeyData(PositionKeyInterpolator*& keys, unsigned& count, int& type, unsigned char& stride) const;
    void GetPercentLoc(float fPercent, unsigned& uiI1, unsigned& uiI2, float& fNormTime);
    void GetLoc(float fTime, unsigned& uiI1, unsigned& uiI2, float& fNormTime);
    void CalcRefFrame(unsigned ui1, unsigned ui2, float fNormTime, NiMatrix3& kRefFrame);
    void UpdatePathTarget(float* time);

    bool GetFollow() const;
    bool IsFollow() const;
    bool IsReverse() const;
    bool IsBank() const;
    bool IsFlag1() const;
    bool GetBit(int bit) const;
    void SetBit(bool value, unsigned short mask);
    void SetConstVelocity(bool value);

    union
    {
        unsigned short m_usFlags;
        unsigned short m_uiObjectFlags;
        unsigned short flags;
        unsigned short m34;
        unsigned short m_34;
    };
    unsigned short unk36;
    union
    {
        unsigned int lastIdx;
        int m38;
        int unk38;
    };
    union
    {
        unsigned int m_uiPercentKeyCount;
        int m3c;
        int unk3c;
    };
    NiPointer<NiPosData> m_spPathData; // +0x40
    NiPointer<NiFloatData> m_spPctData; // +0x44
    union
    {
        float* m_pfPathLengths;
        float* lengths;
        unsigned int* m_pkPartLengths;
        void* m48;
        int unk48;
    };
    union
    {
        float m_fTotalPathLength;
        float totalLength;
        float m4c;
        float m_4c;
        float unk4c;
    };
    union
    {
        float bankAngle;
        float m50;
        float unk50;
        unsigned int m_50;
    };
    union
    {
        float smoothing;
        float m54;
        float unk54;
        unsigned int m_54;
    };
    union
    {
        short axis;
        short unk58;
        unsigned short m58;
        unsigned short m_58;
    };
    short unk5a;
    union
    {
        float maxCurvature;
        float m5c;
        float m_5c;
        float unk5c;
    };
    union
    {
        int bankDirection;
        int m60;
        int unk60;
        unsigned int m_60;
    };
};
