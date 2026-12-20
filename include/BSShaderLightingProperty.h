#pragma once

#include "BSShaderProperty.h"
#include "NiColorA.h"

class ShadowSceneLight;
class NiTriBasedGeom;

// Non-owning light references, unlike ShadowSceneLight's owning geometry list.
// PC 00b71300/00b713c0 receive the list at +0x60, not the property itself.
template<class T> class NiTListItem;
struct ShadowSceneLightPointerList
{
    using Node = NiTListItem<ShadowSceneLight*>;
    Node* head;
    Node* tail;
    unsigned count;

    void MoveBefore(Node* node, Node* target);
    void InsertBefore(Node* target, ShadowSceneLight* const& light);
    void RemoveAll();
    void RemoveNode(Node* node);
    void RemoveFirst(ShadowSceneLight* light);
};

FNV_NI_LAYOUT_CHECK(ShadowLightList_size, sizeof(ShadowSceneLightPointerList), 12, 24);
FNV_NI_LAYOUT_CHECK(ShadowLightList_count, offsetof(ShadowSceneLightPointerList, count), 8, 16);

// PC layout (0x7c): the constructor (0x00b71720) and MakeClone's allocation (push 0x7c at 0x00b71826) both follow
// the PDB: the light list at +0x60, fForcedDarkness = 1.0 at +0x6c, uiReferenceID at +0x70, bLightListChanged at
// +0x74 and kLightListFence at +0x78. The 0x80-byte shader property allocated at many sites (constructor 0x00b6fc90)
// is BSShaderNoLightingProperty.
// pdb: class BSShaderLightingProperty, size 0x7c, bases: BSShaderProperty, 5 members
class BSShaderLightingProperty : public BSShaderProperty
{
  public:
    BSShaderLightingProperty();
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    BSShaderLightingProperty& operator=(const BSShaderLightingProperty& property);

    NiObject* MakeClone(CloningProcess& process);
    void CopyLightingDataTo(BSShaderLightingProperty* property, CloningProcess& process);
    __declspec(noinline) void CopyMemberData(BSShaderLightingProperty* source, CloningProcess& process);
    void CopyMemberData(BSShaderLightingProperty* source, CloningProcess* process);
    static NiObject* CreateObject();

    bool CopyLightingDataTo(ShadowSceneLight* light, NiBound* bound, void*& iter);
    bool CopyLightingDataTo(ShadowSceneLight* light, NiBound* bound, void** iter);
    void SortShadowSceneLights(const NiBound& bound);
    void ResortLights(NiBound* bound);
    bool AreLightsSorted(NiBound* bound);
    ShadowSceneLight* GetFirstAttachedLight(void*& iter);
    ShadowSceneLight* GetFirstAttachedLight(void** iter);
    ShadowSceneLight* GetFirstActiveLight(void*& aitIter);
    ShadowSceneLight* GetFirstActiveLight(void** aitIter);
    ShadowSceneLight* GetNextActiveLight(void*& iter);
    ShadowSceneLight* GetFirstActiveNonShadowLight(void*& iter);
    ShadowSceneLight* GetFirstActiveNonShadowLight(void** iter);
    ShadowSceneLight* GetNextActiveNonShadowLight(void*& iter);
    ShadowSceneLight* GetNextLight(void*& iter);
    ShadowSceneLight* GetNextLight(void** iter);
    ShadowSceneLight* GetNextAttachedLight(void*& iter);
    ShadowSceneLight* GetNextAttachedLight(void** iter);
    ShadowSceneLight* GetNextVisibleNonShadowLight(void*& iter);
    ShadowSceneLight* GetNextVisibleNonShadowLight(void** iter);
    void AttachLight(ShadowSceneLight* light, NiBound* bound);
    bool FindAttachedLight(ShadowSceneLight*, NiBound*, ShadowSceneLightPointerList::Node**);
    void RemoveLight(ShadowSceneLight* light);
    unsigned short GetNumberofLights();
    unsigned short GetNumberOfActiveLights();
    unsigned short GetNumberofActiveNonShadowLights();
    unsigned char IsLightingProperty();

    static void SetShaderConstant(int index, NiColorA value);
    static void SetLight(unsigned int auiLightIndex, ShadowSceneLight* apLight, float afForcedDarkness);
    static void SetLight1x2x(unsigned int index, ShadowSceneLight* light, float scale);
    static void SetPointLight3x(unsigned int index, ShadowSceneLight* light, float scale);
    static void SetSpotLight3x(unsigned int index, ShadowSceneLight* light, float scale);
    static void ResetLights(int count);

    void SetForcedDarkness(float darkness);
    float GetForcedDarkness();
    void SetReferenceID(unsigned int referenceID);
    unsigned int GetReferenceID();
    void FenceAllLights();
    void ClearLights() throw();
    void ClearLights(NiTriBasedGeom* geometry);
    void RemoveFencedLights(NiTriBasedGeom* geometry);
    void SetLightListChanged(bool changed);

    ShadowSceneLightPointerList lLightList;
    float fForcedDarkness;
    unsigned int uiReferenceID;
    bool bLightListChanged;
    unsigned char _pad75[3];
    void* kLightListFence;
};
