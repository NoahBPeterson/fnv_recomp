#pragma once

class Actor;
// HitData view shared by the task payload and the actor's reference holder.
#pragma pack(push, 8)
class BooleanFloatQuery
{
  public:
    Actor* m_pkAttacker;
    char layoutPadding04_pad4[4];
    void* m_pSourceReference;
    int m_uiHitLocation;
    int m_uiHitFlags;
    float afDamageAmount;
    void DecRefCount();  // @ref 0x0087cea0 DecRefCount@BooleanFloatQuery
    float m_fArmorDamage;
    float m_fHealthDamage;
    float m_fLimbDamage;
    float m_fFatigueDamage;
    float m_fSneakAttackMultiplier;
    float m_fCriticalHitMultiplier;
    void* pWeapon;
    float m_fWeaponDamage;
    char m_vOffset1[12];
    char m_vOffset2[12];
    void* m_pHitDataObjectAtOffset50;
    void* m_pHitDataObjectAtOffset54;
    unsigned int uiFlags;
    float m_fHitValueAtOffset5C;
    volatile long BackgroundTask;
    void IncRefCount();
};
#pragma pack(pop)
