// Keep the native scene storage and streaming separate from the VC9
// reconstruction. Both the engine and archive smoke link this object.
#define FNV64_NIPOINTER_INLINE_BODIES
#if !defined(FNV_TEST_COMPILED_NIOBJECT) && !defined(FNV_SEPARATE_SCENE_PROVIDERS)
#include "NiObjectNETEquality.inl"
#endif
#include "NiStream.h"
#include "BSFadeNode.h"
#include "NiBound.h"
#include "NiCollisionObject.h"
#include "NiExtraData.h"
#include "NiProperty.h"
#include "NiTimeController.h"
#include "NiInterpController.h"
#include "NiRenderer.h"
#if defined(FNV_TEST_COMPILED_NIOBJECT) || defined(FNV_SEPARATE_SCENE_PROVIDERS)
// The isolated scene builds do not include the console renderer header unit.
#include "NiRendererCoordinates.inl"
#endif
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "fnv_startup_scene.h"
#include "fnv_native_allocator.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_animation_tracks.inl"

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>

// PC 011f4748 is zero-filled storage. Light teardown (00a72010) and
// renderer shutdown (00a62ae0) must observe the same active renderer.
NiRenderer* NiRenderer::ms_pRenderer = nullptr;

// The minimal transform stores three rows, translation, and scale. Its
// non-default constructors in the matching units initialize those directly.
NiTransform::NiTransform() {}

#include "fnv_native_niobjectnet.inl"
#include "fnv_native_objectnet_stream.inl"
#include "fnv_native_avobject.inl"
#include "fnv_native_avobject_stream.inl"
#include "fnv_native_node.inl"
#include "fnv_native_node_stream.inl"
#include "fnv_native_fadenode.inl"
#include "fnv_native_scene_names.inl"

NiObject* BSFadeNode::CreateObject() { return new BSFadeNode; }

// On this path the typed NiProperty, NiCollisionObject and controller
// references all use their common NiRefObject lifetime.
unsigned NiAVObject::GetRefCount() const { return NiRefObject::GetRefCount(); }
#if !defined(FNV_TEST_COMPILED_NIOBJECT) && !defined(FNV_SEPARATE_SCENE_PROVIDERS)
#include "fnv_native_scene_handles.inl"
#endif
#include "fnv_native_scene_updates.inl"

// @fnv 0x00a6cfe0
void NiTimeController::CopyMemberData(NiTimeController* dest, CloningProcess& process)
{
    NiObject::CopyMemberData(dest, process);
    dest->m_uiObjectFlags = m_uiObjectFlags;
    dest->m_fFrequency = m_fFrequency;
    dest->m_fPhase = m_fPhase;
    dest->m_fLoKeyTime = m_fLoKeyTime;
    dest->m_fHiKeyTime = m_fHiKeyTime;
    dest->m_fStartTime = m_fStartTime;
    dest->m_fLastTime = m_fLastTime;
    dest->m_fWeightedLastTime = m_fWeightedLastTime;
    // Scaled time (+28) is not copied. Do not create a new target here.
    if (m_pkTarget) {
        NiObject* mapped;
        dest->m_pkTarget = m_pkTarget->FindClone(process, mapped) &&
            mapped->GetRTTI() == m_pkTarget->GetRTTI() ? static_cast<NiObjectNET*>(mapped) : nullptr;
    }
    if (auto* next = m_spNext.m_pObject)
        dest->m_spNext = static_cast<NiTimeController*>(next->MakeClone(process));
}

// @fnv 0x00a2f8a0
void NiInterpController::CopyMemberData(NiInterpController* dest, CloningProcess& process)
{
    NiTimeController::CopyMemberData(dest, process);
}

// @fnv 0x00a59e70
void __stdcall NiAVObject::ProcessPropertyClones(
    const NiTPointerList<NiPointer<NiProperty>>& properties, CloningProcess& context)
{
    // The PC starts at the tail and saves the predecessor before dispatch.
    for (auto* link = properties.m_pkTail; link;)
    {
        auto* property = link->m_element.m_pObject;
        link = link->m_pkPrev;
        if (!NiObject::HasProcessedClone(property, context))
            property->ProcessClone(context);
    }
}

// @fnv 0x00a59ec0
void NiAVObject::ProcessClone(CloningProcess& context)
{
    NiObjectNET::ProcessClone(context);
    if (m_kPropertyList.m_kItemCount.m_uiCount)
        ProcessPropertyClones(m_kPropertyList, context);
    if (auto* collision = m_spCollisionObject.m_pObject)
        collision->ProcessClone(context);
}

// @fnv 0x00a5dce0
void NiNode::ProcessClone(CloningProcess& context)
{
    NiAVObject::ProcessClone(context);
    // A5DCF7 performs the lookup, but dispatches to the source children.
    NiObject* mapped;
    FindClone(context, mapped);
    for (unsigned i = 0; i < m_kChildren.m_usSize; ++i)
        if (auto* child = m_kChildren.m_pBase[i].m_pObject)
            child->ProcessClone(context);
}

// @fnv 0x00a86c30
bool NiTransform::operator!=(const NiTransform& other) const
{
    // Component comparisons in PC order: +0 and -0 match; NaNs do not.
    for (unsigned row = 0; row < 3; ++row)
        for (unsigned column = 0; column < 3; ++column)
            if (m_Rotate.m_pEntry[row][column] != other.m_Rotate.m_pEntry[row][column])
                return true;
    return m_Translate.x != other.m_Translate.x || m_Translate.y != other.m_Translate.y ||
           m_Translate.z != other.m_Translate.z || m_fScale != other.m_fScale;
}

namespace {
// Two null slots match. Non-null slots always dispatch to IsEqual, even
// when both references point to the same object.
bool EqualSceneSlot(const NiObject* left, NiObject* right)
{
    return left ? right && left->IsEqual(right) : right == nullptr;
}
}

// @fnv 0x00a5a260
bool NiAVObject::IsEqual(NiObject* other) const
{
    if (!NiObjectNET::IsEqual(other))
        return false;
    const auto* rhs = static_cast<const NiAVObject*>(other);
    if (((m_uFlags ^ rhs->m_uFlags) & APP_CULLED) || m_kLocal != rhs->m_kLocal)
        return false;
    const unsigned count = m_kPropertyList.m_kItemCount.m_uiCount;
    if (count != rhs->m_kPropertyList.m_kItemCount.m_uiCount)
        return false;
    if (count) {
        auto* right = rhs->m_kPropertyList.m_pkHead;
        for (auto* left = m_kPropertyList.m_pkHead; left; left = left->m_pkNext) {
            if (!EqualSceneSlot(left->m_element.m_pObject, right->m_element.m_pObject))
                return false;
            right = right->m_pkNext;
        }
    }
    return EqualSceneSlot(m_spCollisionObject.m_pObject, rhs->m_spCollisionObject.m_pObject);
}

// @fnv 0x00a5e600
bool NiNode::IsEqual(NiObject* other) const
{
    if (!NiAVObject::IsEqual(other))
        return false;
    const auto* rhs = static_cast<const NiNode*>(other);
    if (m_kChildren.m_usSize != rhs->m_kChildren.m_usSize)
        return false;
    for (unsigned i = 0; i < m_kChildren.m_usSize; ++i)
        if (!EqualSceneSlot(m_kChildren.m_pBase[i].m_pObject, rhs->m_kChildren.m_pBase[i].m_pObject))
            return false;
    return true;
}

extern NiBound DAT_011f4288; // Shared empty world bound; viewing does not attach one.

// @fnv 0x00a5ad00
// pdb: NiAVObject::GetViewerStrings | NiAVObject.obj | retail, string-set bridge, high
void NiAVObject::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObjectNET::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(FnvStartup::NiAVObjectRTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString("m_bAppCulled", (m_uFlags & APP_CULLED) != 0));
    if (m_uFlags & 0x800)
        AppendViewerString(*strings, NiGetViewerString("AlwaysDraw", true));

    AppendViewerString(*strings, m_kLocal.m_Translate.GetViewerString_00a59af0("m_localTranslate"));
    AppendViewerString(*strings, m_kLocal.m_Rotate.GetViewerString("m_localRotate"));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fLocalScale", m_kLocal.m_fScale));
    AppendViewerString(*strings, m_kWorld.m_Translate.GetViewerString_00a59af0("m_worldTranslate"));
    AppendViewerString(*strings, m_kWorld.m_Rotate.GetViewerString("m_worldRotate"));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_worldScale", m_kWorld.m_fScale));
    auto* bound = m_kWorldBound ? reinterpret_cast<NiBound*>(m_kWorldBound) : &DAT_011f4288;
    AppendViewerString(*strings, bound->GetViewerString_00a7fb20("WorldBound"));

    AppendViewerString(*strings, NiGetViewerString("SelUpdate", (m_uFlags & 0x2) != 0));
    AppendViewerString(*strings, NiGetViewerString("SelUpdateTransforms", (m_uFlags & 0x4) != 0));
    AppendViewerString(*strings, NiGetViewerString("SelUpdateRigid", (m_uFlags & 0x10) != 0));
    AppendViewerString(*strings, NiGetViewerString("SelUpdatePropControllers", (m_uFlags & 0x8) != 0));
    if (m_kPropertyList.m_kItemCount.m_uiCount)
    {
        for (auto* link = m_kPropertyList.m_pkHead; link; link = link->m_pkNext)
            if (auto* property = link->m_element.m_pObject)
                AppendViewerString(*strings, NiGetViewerString_00a7d5a0(property->GetRTTI()->m_pcName, property));
    }
    if (auto* collision = m_spCollisionObject.m_pObject)
        AppendViewerString(*strings, NiGetViewerString_00a7d5a0("m_spCollisionObject", collision));
    if (m_uFlags & 0x400)
        AppendViewerString(*strings, NiGetViewerString("No Decals", true));
    if (m_uFlags & 0x2000)
        AppendViewerString(*strings, NiGetViewerString("Fixed Bound", true));
}

// @fnv 0x00a5ea70
// pdb: NiNode::GetViewerStrings | NiNode.obj | retail, string-set bridge, high
void NiNode::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiAVObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_kRTTI.m_pcName));
    const auto* bound = reinterpret_cast<const NiBound*>(m_kWorldBound);
    AppendViewerString(*strings, NiGetViewerString("m_bVisual", bound && bound->m_fRadius != 0.0f));
}

void NiAVObject::SetObjectBound(NiBound* bound)
{
    if (m_kWorldBound != reinterpret_cast<FourComponentFloatVector*>(bound))
        FnvMemory::Free(m_kWorldBound);
    m_kWorldBound = reinterpret_cast<FourComponentFloatVector*>(bound);
    FnvStartup::SetSceneBits(m_uFlags, 0x80000, bound != nullptr);
}

void NiAVObject::EnsureWorldBound()
{
    if (m_kWorldBound)
        return;
    auto* bytes = FnvMemory::Allocate(sizeof(NiBound));
    if (!bytes)
        throw std::bad_alloc();
    // Establish an empty bound before publishing it to the scene node.
    auto* bound = ::new (bytes) NiBound;
    bound->m_kCenter.x = bound->m_kCenter.y = bound->m_kCenter.z = 0.0f;
    bound->m_fRadius = 0;
    SetObjectBound(bound);
}

namespace {
void MultiplyRotation(NiMatrix3& output, const NiMatrix3& left, const NiMatrix3& right)
{
    NiMatrix3 result;
    for (unsigned row = 0; row < 3; ++row)
        for (unsigned column = 0; column < 3; ++column) {
            float value = 0;
            for (unsigned i = 0; i < 3; ++i)
                value += left.m_pEntry[row][i] * right.m_pEntry[i][column];
            result.m_pEntry[row][column] = value;
        }
    output = result;
}

void RotatePoint(NiPoint3& output, const NiMatrix3& rot, const NiPoint3& input)
{
    auto row = [&](unsigned n) {
        return rot.m_pEntry[n][0] * input.x + rot.m_pEntry[n][1] * input.y + rot.m_pEntry[n][2] * input.z;
    };
    const auto x = row(0), y = row(1), z = row(2);
    output.x = x;
    output.y = y;
    output.z = z;
}
}

void NiAVObject::UpdateWorldData(NiUpdateData& update)
{
    if (auto* collision = m_spCollisionObject.m_pObject)
        collision->Unk_24(update);
    else
        UpdateWorldLoc();
}

void NiAVObject::UpdateWorldLoc()
{
    if (!m_pkParent) {
        m_kWorld = m_kLocal;
        return;
    }
    const auto& parent = m_pkParent->m_kWorld;
    if (m_uFlags & 0x200) {
        m_kWorld = parent;
        return;
    }
    MultiplyRotation(m_kWorld.m_Rotate, parent.m_Rotate, m_kLocal.m_Rotate);
    m_kWorld.m_fScale = parent.m_fScale * m_kLocal.m_fScale;
    auto& out = m_kWorld.m_Translate;
    RotatePoint(out, parent.m_Rotate, m_kLocal.m_Translate);
    out.x = out.x * parent.m_fScale + parent.m_Translate.x;
    out.y = out.y * parent.m_fScale + parent.m_Translate.y;
    out.z = out.z * parent.m_fScale + parent.m_Translate.z;
}

void NiAVObject::ApplyTransform(const NiMatrix3& rotation, const NiPoint3& translation, bool onLeft)
{
    auto& local = m_kLocal.m_Translate;
    if (onLeft) {
        RotatePoint(local, rotation, local);
        local.x += translation.x;
        local.y += translation.y;
        local.z += translation.z;
        MultiplyRotation(m_kLocal.m_Rotate, rotation, m_kLocal.m_Rotate);
    } else {
        NiPoint3 delta;
        RotatePoint(delta, m_kLocal.m_Rotate, translation);
        local.x += delta.x; local.y += delta.y; local.z += delta.z;
        MultiplyRotation(m_kLocal.m_Rotate, m_kLocal.m_Rotate, rotation);
    }
}

unsigned NiNode::GetNumChildren() { return m_kChildren.m_usSize; }
// 00453470 -> 009938b0: occupied slots, not the span returned by GetNumChildren.
unsigned NiNode::NiNode_GetChildCount() { return m_kChildren.m_usESize; }
NiAVObject* NiNode::GetChildAt(unsigned index)
{
    return index < m_kChildren.m_usSize ? m_kChildren.m_pBase[index].m_pObject : nullptr;
}
NiAVObject* NiNode::NiNode_GetAtChecked(unsigned index) { return GetChildAt(index); }

NiAVObject* NiNode::GetObjectByName(const NiFixedString& name) const
{
    if (auto* self = NiAVObject::GetObjectByName(name))
        return self;
    for (unsigned i = 0; i < m_kChildren.m_usSize; ++i)
        if (const auto* child = m_kChildren.m_pBase[i].m_pObject)
            if (auto* found = child->GetObjectByName(name))
                return found;
    return nullptr;
}
