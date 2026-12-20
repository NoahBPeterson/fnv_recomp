#pragma once

#include "NiFloatInterpController.h"

class NiTexturingProperty__Map;

enum NiTextureTransformController__TransformMember
{
    NiTextureTransformController__TransformMember_TT_TRANSLATE_U = 0,
    NiTextureTransformController__TransformMember_TT_TRANSLATE_V = 1,
    NiTextureTransformController__TransformMember_TT_ROTATE = 2,
    NiTextureTransformController__TransformMember_TT_SCALE_U = 3,
    NiTextureTransformController__TransformMember_TT_SCALE_V = 4
};

// pdb: class NiTextureTransformController, size 0x50, bases: NiFloatInterpController, 6 members
class NiTextureTransformController : public NiFloatInterpController
{
public:
    unsigned int m_uiLastIdx; // src: XBOX_RETAIL_PDB +0x38 (old: m_uiLastKeyIndex)
    NiTexturingProperty__Map* m_pkMap; // src: XBOX_RETAIL_PDB +0x3c (old: m_pTaskMap)
    bool m_bShaderMap; // src: XBOX_RETAIL_PDB +0x40 (old: m_bIsBumpMap)
    unsigned char layoutPadding41[3];
    unsigned int m_uiMapIndex; // src: XBOX_RETAIL_PDB +0x44 (old: m_uiTextureMapIndex)
    NiTextureTransformController__TransformMember m_eMember; // src: XBOX_RETAIL_PDB +0x48 (old: m_eTransformMember)
    mutable char* m_pcCtlrID; // src: XBOX_RETAIL_PDB +0x4c (old: m_pCachedControllerID)

    virtual const char* GetControllerID() const;
    virtual void Update(NiUpdateData& UpdateData);
    bool TargetIsRequired(NiObjectNET* object) const override;
    bool IsTextureMapValid();
    NiTextureTransformController(NiObjectNET* pkTarget, NiTexturingProperty__Map* pkMap,
                                 NiTextureTransformController__TransformMember eMember) throw();
};

