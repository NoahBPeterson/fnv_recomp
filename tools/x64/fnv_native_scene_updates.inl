// Native scene update methods shared by the Win32 game and the scene checks.
// Keep NiAVObject's base vtable separate from overrides in NiNode.
#include "NiCullingProcess.h"
#include "NiTListItem.h"
#include "NiUpdateData.h"
#include "NiDefaultBound.h"
#include "NiMaterialProperty.h"

// PC 00a5a0e0: walk the controller chain, stopping at the first transform.
bool __fastcall HasAVTransformController(const NiAVObject* object)
{
    for (auto* c = object->m_spControllers; c; c = c->m_spNext.m_pObject)
        if (c->IsTransformController())
            return true;
    return false;
}

// PC 00a5a450: use the live property list, not the cached 0x40000 flag.
void NiAVObject::SetSelectiveUpdateFlags(bool& selective, bool transforms, bool& rigid)
{
    rigid = !HasAVTransformController(this) && !(m_uFlags & 0x80u);
    transforms = transforms || !rigid;
    const bool properties = GetHasPropertyController();
    selective = properties || transforms || m_spControllers;
    m_uFlags = (m_uFlags & ~0x1eu) | (selective ? 2u : 0u) | (transforms ? 4u : 0u)
        | (properties ? 8u : 0u) | 0x10u;
}

// PC 00a59e50: only the first attached material reaches renderer slot 61.
void NiAVObject::PurgeRendererData(NiRenderer* renderer)
{
    auto* property = static_cast<NiMaterialProperty*>(GetProperty(NiProperty::MATERIAL));
    if (property)
        renderer->PurgeMaterial(property);
}

// PC 00a5e440, slot 40. Unlike a leaf, the stored rigid bit describes
// the children. A transform on this node changes only the outgoing result.
void NiNode::SetSelectiveUpdateFlags(bool& selective, bool transforms, bool& rigid)
{
    const bool animated = HasAVTransformController(this);
    transforms = transforms || animated || (m_uFlags & 0x80u);
    selective = transforms;
    rigid = true;
    for (unsigned i = 0; i < m_kChildren.m_usSize; ++i) {
        if (auto* child = m_kChildren.m_pBase[i].m_pObject) {
            bool childSelective = false;
            bool childRigid = true;
            child->SetSelectiveUpdateFlags(childSelective, transforms, childRigid);
            if (childSelective)
                selective = true;
            if (!childRigid)
                rigid = false;
        }
    }
    const bool properties = GetHasPropertyController();
    if (properties || m_spControllers)
        selective = true;
    m_uFlags = (m_uFlags & ~0x1eu) | (selective ? 2u : 0u) | (transforms ? 4u : 0u)
        | (properties ? 8u : 0u) | (rigid ? 0x10u : 0u);
    if (animated)
        rigid = false;
}

// PC 00a5dc30, slot 54. The callbacks may change the array and its length.
void NiNode::PurgeRendererData(NiRenderer* renderer)
{
    NiAVObject::PurgeRendererData(renderer);
    for (unsigned i = 0; i < m_kChildren.m_usSize; ++i)
        if (auto* child = m_kChildren.m_pBase[i].m_pObject)
            child->PurgeRendererData(renderer);
}

// PC 0x00a5d7c0, property slot 36. Fetch the next controller after Update.
void NiProperty::Update(NiUpdateData& data)
{
    for (auto* c = m_spControllers; c; c = c->m_spNext.m_pObject)
        c->Update(data);
}

// PC 0x004eff50 calls 0x004f0000 (cached flag), not 0x00a5a110
// (search the list). Advance the list cursor before invoking a property.
void NiAVObject::UpdateTimeControllers(NiUpdateData& data, bool properties)
{
    if (properties && (m_uFlags & 0x40000u)) {
        auto* pos = m_kPropertyList.m_pkHead;
        while (pos) {
            auto* entry = pos;
            pos = pos->m_pkNext;
            auto* property = entry->m_element.m_pObject;
            if (property && property->m_spControllers)
                property->Update(data);
        }
    }
    for (auto* c = m_spControllers; c; c = c->m_spNext.m_pObject)
        c->Update(data);
}

// The PC AVObject, node and geometry tables all use 00a89af0 (ret 4)
// at +0x94 and +0x98. Keep the two virtual hooks distinct.
void NiAVObject::SetMaterialNeedsUpdate(bool) {}
void NiAVObject::SetDefaultMaterialNeedsUpdateFlag(bool) {}

// PC 00a59c60 and 00a59c90 use distinct downward slots. Both read
// the parent after the callback, unlike the node's upward pass.
void NiAVObject::Update(NiUpdateData& data)
{
    UpdateDownwardPass(data, 0);
    if (m_pkParent)
        m_pkParent->UpdateUpwardPass();
}

void NiAVObject::UpdateSelected(NiUpdateData& data)
{
    UpdateSelectedDownwardPass(data, 0);
    if (m_pkParent)
        m_pkParent->UpdateUpwardPass();
}

// PC 00a59cc0, 00a59db0, 00a59cf0
void NiAVObject::PreAttachUpdate(NiNode* eventualParent, NiUpdateData& data)
{
    m_pkParent = eventualParent;
    UpdateDownwardPass(data, 0);
    m_pkParent = nullptr;
}

void NiAVObject::FinalizeAttachUpdate(NiNode*)
{
    m_pkParent = nullptr;
}

void NiAVObject::CompleteAttachUpdate()
{
    m_pkParent->UpdateUpwardPass();
}

// PC 00a5db30
void NiNode::UpdateUpwardPass()
{
    NiNode* parent = m_pkParent;
    UpdateWorldBound();
    if (parent)
        parent->UpdateUpwardPass();
}

// PC 00a5a110
bool NiAVObject::GetHasPropertyController() const
{
    auto* entry = m_kPropertyList.m_pkHead;
    while (entry) {
        auto* property = entry->m_element.m_pObject;
        entry = entry->m_pkNext;
        if (property && property->m_spControllers)
            return true;
    }
    return false;
}

// PC 0x00a5a140: the parent-state argument is unused on a plain AV object.
void NiAVObject::UpdatePropertiesDownwardPass(NiPropertyState*)
{
    if (GetHasPropertyController())
        m_uFlags |= 0x40000u;
    else
        m_uFlags &= ~0x40000u;
}

// PC 0x00a5a030, 0x00a59f90. These gates are bytes after the float,
// not fields in the time union.
void NiAVObject::UpdateControllers(NiUpdateData& data)
{
    UpdateTimeControllers(data, true);
}

// PC 00a5e280: take the slot count after the controller callbacks.
void NiNode::UpdateControllers(NiUpdateData& data)
{
    UpdateTimeControllers(data, true);
    const unsigned count = m_kChildren.m_usSize;
    for (unsigned i = 0; i < count; ++i)
        if (auto* child = m_kChildren.m_pBase[i].m_pObject)
            child->UpdateControllers(data);
}

void NiAVObject::UpdateDownwardPass(NiUpdateData& data, unsigned)
{
    if (data.pad1)
        UpdateTimeControllers(data, true);
    UpdateWorldData(data);
    UpdateWorldBound();
}

// Both slots +0xa8 and +0xac in 0x0109b00c point to 0x00a59fd0.
// The qualified call keeps the shared base behavior even on a subclass
// that overrides only its rigid update.
void NiAVObject::UpdateSelectedDownwardPass(NiUpdateData& data, unsigned flags)
{
    NiAVObject::UpdateRigidDownwardPass(data, flags);
}

void NiAVObject::UpdateRigidDownwardPass(NiUpdateData& data, unsigned)
{
    const char previous = data.pad1;
    data.pad1 = static_cast<char>((m_uFlags >> 3) & 1u);
    UpdateTimeControllers(data, true);
    data.pad1 = previous;
    if ((m_uFlags & 4u) && !data.pad2) {
        UpdateWorldData(data);
        UpdateWorldBound();
    }
}

// PC 0x00a59d80
void NiAVObject::UpdateTransformAndBounds(NiUpdateData& data)
{
    if (m_uFlags & 4u) {
        UpdateWorldData(data);
        UpdateWorldBound();
    }
}

// PC 0x0109b00c + 0xbc -> 0x00a29680 (ret); +0xd4 -> 0x00a89af0
// (ret 4). A plain NiAVObject has neither child bounds nor visible geometry.
void NiAVObject::UpdateWorldBound() {}
void NiAVObject::OnVisible(NiCullingProcess&) {}

// PC 0x00a59e00. Cull asks the culler to process this object; OnVisible
// is the separate virtual callback invoked by the culler.
void NiAVObject::Cull(NiCullingProcess& culler)
{
    if (!(m_uFlags & 1u))
        culler.Process(this);
}

// PC 0x00a5dbe0
void NiNode::OnVisible(NiCullingProcess& culler)
{
    const auto* bound = reinterpret_cast<const NiBound*>(m_kWorldBound);
    if (!bound || bound->m_fRadius == 0.0f)
        return;
    for (unsigned index = 0, count = GetNumChildren(); index < count; ++index)
        if (auto* child = GetChildAt(index))
            child->Cull(culler);
}

namespace
{
constexpr unsigned kSceneBounds = 0x80000u;
constexpr unsigned kFixedBounds = 0x02000u;
constexpr unsigned kBoundMask = kSceneBounds | kFixedBounds;

NiBound* WorldSphere(const NiAVObject& object)
{
    return reinterpret_cast<NiBound*>(object.m_kWorldBound);
}

// The PC snapshots the slot count, but reloads the storage after every
// child callback. A child may grow the array or change the parent's flags.
template<class Visit>
void VisitBoundChildren(NiNode& node, bool refresh, Visit visit)
{
    const unsigned count = node.m_kChildren.m_usSize;
    const auto mode = node.m_uFlags & kBoundMask;
    bool seeding = mode == kSceneBounds;
    if (mode == kBoundMask)
        node.EnsureWorldBound();
    if (seeding && refresh && node.m_kWorldBound)
        WorldSphere(node)->m_fRadius = 0.0f;

    for (unsigned i = 0; i < count; ++i) {
        auto* child = node.m_kChildren.m_pBase[i].m_pObject;
        if (!child)
            continue;
        visit(*child);
        if (!seeding && (node.m_uFlags & kBoundMask) != kSceneBounds)
            continue;
        const auto* sphere = WorldSphere(*child);
        if (!sphere || sphere->m_fRadius == 0.0f)
            continue;
        if (seeding) {
            if (!refresh)
                continue;
            node.EnsureWorldBound();
            sphere = WorldSphere(*child);
            if (!sphere)
                sphere = &DAT_011f4288;
            auto* target = WorldSphere(node);
            target->m_kCenter = sphere->m_kCenter;
            target->m_fRadius = sphere->m_fRadius;
            seeding = false;
        } else {
            WorldSphere(node)->Merge(sphere);
        }
    }
}
}

// PC 00a5dd70
void NiNode::UpdateDownwardPass(NiUpdateData& data, unsigned flags)
{
    if (data.pad1)
        UpdateTimeControllers(data, true);
    UpdateWorldData(data);
    flags |= m_uFlags & APP_CULLED_MASK;
    VisitBoundChildren(*this, true, [&](NiAVObject& child) {
        child.UpdateDownwardPass(data, flags);
    });
}

// PC 00a5ded0. A skipped child can still contribute its current bound.
void NiNode::UpdateSelectedDownwardPass(NiUpdateData& data, unsigned flags)
{
    const char saved = data.pad1;
    data.pad1 = static_cast<char>((m_uFlags >> 3) & 1u);
    UpdateTimeControllers(data, true);
    const bool refresh = !data.pad2;
    data.pad1 = saved;
    if ((m_uFlags & 4u) && refresh)
        UpdateWorldData(data);
    flags |= m_uFlags & APP_CULLED_MASK;
    VisitBoundChildren(*this, refresh, [&](NiAVObject& child) {
        if (child.m_uFlags & 2u) {
            if (child.m_uFlags & 0x10u)
                child.UpdateRigidDownwardPass(data, flags);
            else
                child.UpdateSelectedDownwardPass(data, flags);
        }
    });
}

// PC 00a5e1f0. The node's rigid pass does not recompute bounds or
// gate its own world transform on the packet's second flag.
void NiNode::UpdateRigidDownwardPass(NiUpdateData& data, unsigned flags)
{
    const char saved = data.pad1;
    data.pad1 = static_cast<char>((m_uFlags >> 3) & 1u);
    UpdateTimeControllers(data, true);
    data.pad1 = saved;
    if (m_uFlags & 4u)
        UpdateWorldData(data);
    flags |= m_uFlags & APP_CULLED_MASK;
    const unsigned count = m_kChildren.m_usSize;
    for (unsigned i = 0; i < count; ++i) {
        auto* child = m_kChildren.m_pBase[i].m_pObject;
        if (child && (child->m_uFlags & 2u))
            child->UpdateRigidDownwardPass(data, flags);
    }
}

// PC 00a5e0b0
void NiNode::UpdateTransformAndBounds(NiUpdateData& data)
{
    if (m_uFlags & 4u)
        UpdateWorldData(data);
    VisitBoundChildren(*this, true, [&](NiAVObject& child) {
        child.UpdateTransformAndBounds(data);
    });
}

// PC 00a5e2d0. Unlike the downward passes, an empty set of children
// leaves the old radius untouched and the bound mask is read only once.
void NiNode::UpdateWorldBound()
{
    if ((m_uFlags & kBoundMask) != kSceneBounds)
        return;
    const unsigned count = m_kChildren.m_usSize;
    bool first = true;
    for (unsigned i = 0; i < count; ++i) {
        const auto* child = m_kChildren.m_pBase[i].m_pObject;
        const auto* sphere = child ? WorldSphere(*child) : nullptr;
        if (!sphere || sphere->m_fRadius == 0.0f)
            continue;
        if (first) {
            EnsureWorldBound();
            sphere = WorldSphere(*child);
            if (!sphere)
                sphere = &DAT_011f4288;
            auto* target = WorldSphere(*this);
            target->m_kCenter = sphere->m_kCenter;
            target->m_fRadius = sphere->m_fRadius;
            first = false;
        } else {
            WorldSphere(*this)->Merge(sphere);
        }
    }
}

// PC 00b4ded0 is a tail jump with both arguments and the receiver intact.
void BSFadeNode::UpdateDownwardPass(NiUpdateData& data, unsigned flags)
{
    NiNode::UpdateDownwardPass(data, flags);
}
