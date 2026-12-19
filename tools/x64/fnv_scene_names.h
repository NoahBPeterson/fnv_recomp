#pragma once

class NiAVObject;
class NiNode;
class NiFixedString;
class NiControllerSequence;

void FnvSetSceneName(void* object, const NiFixedString& name);
NiControllerSequence* FnvFindSequence(void* manager, const NiFixedString& name);

// Non-owning references into the player's loaded first- and third-person models.
namespace FnvPlayerNodes {
    extern NiAVObject* looking;
    extern NiAVObject* first;
    extern NiAVObject* third;
    extern NiAVObject* skeleton;
}

// The getters address the shared string objects, never their text buffers.
NiFixedString* FixedStrings_QWeapon();
NiFixedString* FixedStrings_QBip01Head();
NiFixedString* FixedStrings_QBip01Neck();
NiFixedString* FixedStrings_QBip01Spine();
NiFixedString* FixedStrings_QBip01Spine1();
NiFixedString* FixedStrings_QBip01Yaw();
NiFixedString* FixedStrings_QBip01Pitch();
NiFixedString* FixedStrings_QSpecialIdle_AreaEffect();
const NiFixedString& FixedStrings_QAttachSound();
NiFixedString* FixedStrings_QRaceHeadBiped();
NiFixedString* FixedStrings_QRaceHeadSkinned();
NiFixedString* FixedStrings_QHeadAnims();
NiFixedString* FixedStrings_QMagicNode();
NiFixedString* FixedStrings_GetGrass();
NiFixedString* FixedStrings_GetDecal();
const NiFixedString& FixedStrings_GetBip();
const NiFixedString& FixedStrings_GetBip01Looking();
const NiFixedString& FixedStrings_GetCamera1st();
const NiFixedString& FixedStrings_GetAttachLight();
const NiFixedString& FixedStrings_QSkinnedDecalNode();
const NiFixedString& FixedStrings_QPinnedLimb();

NiAVObject* BSUtilities_GetObjectByName_004ade00(NiNode*, const NiFixedString&);
NiAVObject* BSUtilities_GetObjectByName_004ade00(NiAVObject*, const NiFixedString&);
NiAVObject* BSUtilities_GetObjectByName_00c4b470(NiAVObject*, const NiFixedString&, bool);

// Some matching units describe subtrees with local, non-owning class views.
// Convert only at that boundary. Keep the lookup and the name pointer typed.
template<class View>
View* FnvFindSceneObject(void* scene, const NiFixedString* name)
{
    return name ? reinterpret_cast<View*>(
        BSUtilities_GetObjectByName_004ade00(static_cast<NiAVObject*>(scene), *name)) : nullptr;
}
