#pragma once

class NiAVObject;
class NiNode;
class TESObjectCELL;

// 004aa3a0 stores the cell in the first word. The embedded texture map
// follows it; its construction and destruction are separate operations.
struct BGSTextureUseMap
{
    TESObjectCELL* defaultUser;
    void CollectTexUseData(NiNode* apNode, TESObjectCELL* apDefaultUser, bool abCheckActors);
    void BGSTextureUseMap_CollectTexUseDataRecursive(NiAVObject* obj, bool abCheckActors);
};
