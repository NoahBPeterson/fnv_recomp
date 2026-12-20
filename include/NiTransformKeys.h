#pragma once

#include "NiAnimationKey.h"
#include "NiPoint3.h"
#include "NiQuaternion.h"

// Common prefixes only: use the registered byte stride to reach the next key.
class PositionKeyInterpolator : public NiAnimationKey
{
  public:
    NiPoint3 m_kPositionValue;
    const NiPoint3& GetPos() const
    {
        return m_kPositionValue;
    }
    PositionKeyInterpolator* GetKeyAtIndex(unsigned int index, unsigned char size)
    {
        return reinterpret_cast<PositionKeyInterpolator*>(reinterpret_cast<char*>(this) + index * size);
    }
    static NiPoint3 InterpolatePosition(float fTime, PositionKeyInterpolator* pkKeys, KeyType eType, unsigned int uiNumKeys,
                                        unsigned int& uiLastIdx, unsigned char ucSize);
};

class TimedRotationKey : public NiAnimationKey
{
  public:
    NiQuaternion m_kRotationValue;
    static NiQuaternion __cdecl InterpolatePosition(float fTime, TimedRotationKey* pkKeys, NiAnimationKey::KeyType eType,
                                                    unsigned int uiNumKeys, unsigned int& ruiLastIndex,
                                                    unsigned char ucKeySize);
};

static_assert(sizeof(PositionKeyInterpolator) == 16, "position track prefix");
static_assert(sizeof(TimedRotationKey) == 20, "rotation track prefix");
