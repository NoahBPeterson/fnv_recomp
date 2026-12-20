#pragma once

#include <stddef.h>
#include "BSSimpleList.h"
#include "NiPointer.h"

class Actor;
class BGSCameraShot;
class ExtraDataList;
class ImageSpaceModifierInstance;
class NiLight;
class Projectile;
class ShadowSceneLight;
class TESBoundObject;
class TESIdleForm;
class TESObjectREFR;
class VATSCommand;

// pdb: class VATS, size 0x48, 17 members
class VATS
{
  public:
    BSSimpleList<VATSCommand*> commandList; // src: XBOX_RETAIL_PDB +0x0 (old: m_kCommandList)
    int eMode;
    BSSimpleList<BGSCameraShot*>* pCameraList; // src: XBOX_RETAIL_PDB +0xc (old: m_pCameraShotList)
    BGSCameraShot* pCamera;
    float fCameraTimer; // src: XBOX_RETAIL_PDB +0x14 (old: m_fCameraTime)
    float fCameraMinTimer; // src: XBOX_RETAIL_PDB +0x18 (old: m_fCameraDuration)
    Projectile* pFirstProjectile; // src: XBOX_RETAIL_PDB +0x1c (old: m_pSource)
    Projectile* pLastProjectile; // src: XBOX_RETAIL_PDB +0x20 (old: m_pTargetProjectile)
    TESIdleForm* pMeleeAttack; // src: XBOX_RETAIL_PDB +0x24 (old: m_pIdleForm)
    ImageSpaceModifierInstance* pImagespaceMod; // src: XBOX_RETAIL_PDB +0x28 (old: m_pImagespaceModifier)
    ImageSpaceModifierInstance* pTransitionImagespaceMod;
    bool bAiming; // src: XBOX_RETAIL_PDB +0x30 (old: bIsPlayer)
    unsigned char layoutPadding31[3];
    NiPointer<ShadowSceneLight> spVATSLight; // src: XBOX_RETAIL_PDB +0x34 (old: m_spShadowSceneLight)
    bool bFirstVatsAttack; // src: XBOX_RETAIL_PDB +0x38 (old: m_bShadowLightEnabled)
    unsigned char layoutPadding39[3];
    int iKillCount; // src: XBOX_RETAIL_PDB +0x3c (old: m_iShadowLightState)
    TESBoundObject* pUnEquipWeapon; // src: XBOX_RETAIL_PDB +0x40 (old: m_pCurrentWeaponObject)
    ExtraDataList* pUnEquipExtra; // src: XBOX_RETAIL_PDB +0x44 (old: m_pWeaponExtraData)
    VATS();
    ~VATS();
    void ResetCameraShot();
    void SetMode(int mode, bool force);
    void SetVATSLight(NiLight* light, bool removeOld);
    void SetPointers(void* object, void* extra);
    float GetModeTimeMultiplier();
    void QuitVATSPlayback(bool abForceQuit, bool abFinishCommandPlayback);
    void QueueAction(VATSCommand*);
    void ForceTargetKillShot(TESObjectREFR*, int);
    void UpdateVATSLight(Actor*);
    void ProcessVATSCommands();
    void RemoveCommandsForTarget(TESObjectREFR*);
    bool IsMeleeCommand(VATSCommand*);
    bool VATS_GetLineOfSight(VATSCommand*);
    void UpdateMeleeAttack(VATSCommand*);
    void FreeHeadAction();
    bool UseNextCamera();
    VATSCommand* VATS_GetCurrentAction();
    void HandleCommand(VATSCommand*);
    void SetValue(int);
    void EvaluateCommand(VATSCommand*);
};

static_assert(sizeof(void*) != 4 ||
              (sizeof(VATS) == 0x48 && offsetof(VATS, eMode) == 8 &&
               offsetof(VATS, pCamera) == 0x10 && offsetof(VATS, pMeleeAttack) == 0x24 &&
               offsetof(VATS, pImagespaceMod) == 0x28 && offsetof(VATS, pTransitionImagespaceMod) == 0x2c &&
               offsetof(VATS, spVATSLight) == 0x34 && offsetof(VATS, bFirstVatsAttack) == 0x38 &&
               offsetof(VATS, pUnEquipWeapon) == 0x40 && offsetof(VATS, pUnEquipExtra) == 0x44),
              "VATS Win32 layout");

// PC startup FAE180 and exit FD9E10 both target this instance.
extern VATS g_011f2250;
