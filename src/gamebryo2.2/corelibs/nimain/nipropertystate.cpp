#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiPropertyState.h"
#include "RecursiveSpinLock.h"
#include "NiStream.h"
#include "NiAVObject.h"
#include "NiNode.h"
#include "NiTListItem.h"
#include "MemoryManagerGlobals.h"
#include <new>
#include "NiPointer.h"
#include "NiObjectNET_inline.h"
#include "NiAlphaProperty.h"
#include "NiCullingProperty.h"
#include "NiMaterialProperty.h"
#include "NiShadeProperty.h"
#include "NiStencilProperty.h"
#include "NiTexturingProperty.h"
#include "NiRTTI.h"

FNV_NI_LAYOUT_CHECK(NiPropertyState_slot_count, sizeof(NiPropertyState::m_aspProps) / sizeof(NiProperty*),
                    NiProperty::COUNT, NiProperty::COUNT);
#if defined(_M_IX86)
static_assert(offsetof(NiMaterialProperty, m_pvRendererData) == 0x48);
#endif

// PC 011f42a0: property traversals nest. This is not Core's global lock.
RecursiveSpinLock NiPropertyState::ms_kPropertyLock;

// PC 011F49A4 is queried by the shader manager before a map is loaded.
// @fnv 0x00fb5970
const NiRTTI NiTexturingProperty::ms_RTTI("NiTexturingProperty", &NiProperty::ms_RTTI);

// Keep the PC default owners distinct from the adjacent RTTI descriptors.
NiPointer<NiCullingProperty> NiCullingProperty::ms_pDefaultProperty;     // 011f5d28
NiPointer<NiMaterialProperty> NiMaterialProperty::ms_pDefaultProperty;   // 011f4a64
NiPointer<NiStencilProperty> NiStencilProperty::ms_pDefaultProperty;     // 011f4a14
NiPointer<NiTexturingProperty> NiTexturingProperty::ms_pDefaultProperty; // 011f49ac
NiFixedString NiTexturingProperty::ms_kTextureMapNames[10];             // 011f49b0

NiCullingProperty* NiCullingProperty::GetDefault()
{
    return ms_pDefaultProperty.m_pObject;
}

void NiCullingProperty::SetDefault(NiCullingProperty* property)
{
    ms_pDefaultProperty = property;
}

NiMaterialProperty* NiMaterialProperty::GetDefault()
{
    return ms_pDefaultProperty.m_pObject;
}

void NiMaterialProperty::SetDefault(NiMaterialProperty* property)
{
    ms_pDefaultProperty = property;
}

NiStencilProperty* NiStencilProperty::GetDefault()
{
    return ms_pDefaultProperty.m_pObject;
}

void NiStencilProperty::SetDefault(NiStencilProperty* property)
{
    ms_pDefaultProperty = property;
}

NiTexturingProperty* NiTexturingProperty::GetDefault()
{
    return ms_pDefaultProperty.m_pObject;
}

// PC 00a6b410 assigns these in order after installing the default property.
void NiTexturingProperty::InitializeMapNames()
{
    static const char* const names[] = {
        "Base", "Dark", "Detail", "Gloss", "Glow", "Bump", "Normal", "Parallax", "Decal", "Shader"
    };
    static_assert(sizeof(names) / sizeof(*names) == sizeof(ms_kTextureMapNames) / sizeof(*ms_kTextureMapNames));
    for (unsigned i = 0; i < sizeof(names) / sizeof(*names); ++i)
    {
        auto& handle = ms_kTextureMapNames[i].m_kHandle;
        if (handle != names[i])
        {
            auto* old = handle;
            handle = NiGlobalStringTable::AddString(names[i]);
            NiGlobalStringTable::DecRefCount(old);
        }
    }
}

// @fnv 0x00a6a6f0
void NiTexturingProperty__SDMShutdown()
{
    NiTexturingProperty::ms_pDefaultProperty = nullptr;
    for (auto& name : NiTexturingProperty::ms_kTextureMapNames)
    {
        auto* old = name.m_kHandle;
        if (old)
        {
            name.m_kHandle = NiGlobalStringTable::AddString(nullptr);
            NiGlobalStringTable::DecRefCount(old);
        }
    }
}

namespace {
void ReplaceProperty(NiProperty*& slot, NiProperty* next)
{
    if (slot == next)
        return;
    if (slot)
        slot->DecRefCount();
    slot = next;
    if (slot)
        slot->IncRefCount();
}
}

// @fnv 0x00a59f50
void NiPropertyState::SetSlot(NiProperty* property)
{
    // PC +0x8c is called twice for eligible properties. COUNT itself is
    // a sentinel, not a concrete type or an eighth pointer in the state.
    if (!property || property->GetType() > NiProperty::COUNT)
        return;
    const unsigned slot = property->GetType();
    if (slot < NiProperty::COUNT)
        ReplaceProperty(m_aspProps[slot], property);
}

void NiPropertyState::ApplyLocalProperties(const NiAVObject& object)
{
    // Both callers hold ms_kPropertyLock. Later entries replace earlier
    // ones of the same type, unlike the first-match GetProperty query.
    auto* node = object.m_kPropertyList.m_pkHead;
    while (node)
    {
        auto* property = node->m_element.m_pObject;
        node = node->m_pkNext;
        SetSlot(property);
    }
}

// @fnv 0x00a5a170
void NiAVObject::PushLocalProperties(NiPropertyState* parent, bool copyOnChange, NiPropertyState*& output)
{
    if (!m_kPropertyList.m_kItemCount.m_uiCount)
    {
        output = parent;
        return;
    }
    NiPropertyState::ms_kPropertyLock.Lock(nullptr);
    auto* state = parent;
    if (copyOnChange)
    {
        void* memory = g_memoryManager.Allocate(sizeof(NiPropertyState));
        state = memory ? ::new (memory) NiPropertyState(*parent) : nullptr;
    }
    if (state)
        state->ApplyLocalProperties(*this);
    NiPropertyState::ms_kPropertyLock.Unlock();
    output = state;
}

// @fnv 0x00a89ab0
NiPropertyState::NiPropertyState() throw() : m_aspProps{}
{
    Reset();
}

// @fnv 0x00a89960
void NiPropertyState::Reset()
{
    ReplaceProperty(m_aspProps[NiProperty::ALPHA], NiAlphaProperty::GetDefault());
    ReplaceProperty(m_aspProps[NiProperty::CULLING], NiCullingProperty::GetDefault());
    ReplaceProperty(m_aspProps[NiProperty::MATERIAL], NiMaterialProperty::GetDefault());
    ReplaceProperty(m_aspProps[NiProperty::SHADE], NiShadeProperty::GetDefault());
    ReplaceProperty(m_aspProps[NiProperty::STENCIL], NiStencilProperty::GetDefault());
    ReplaceProperty(m_aspProps[NiProperty::TEXTURING], NiTexturingProperty::GetDefault());
    // The PC does not reset the wireframe slot.
}

// @fnv 0x00a89810
NiPropertyState::NiPropertyState(const NiPropertyState& other) : m_aspProps{}
{
    *this = other;
}

// @fnv 0x00a89900
NiPropertyState& NiPropertyState::operator=(const NiPropertyState& other)
{
    for (unsigned i = 0; i < NiProperty::COUNT; ++i)
        ReplaceProperty(m_aspProps[i], other.m_aspProps[i]);
    return *this;
}

// @fnv 0x00a89890
NiPropertyState::~NiPropertyState()
{
    for (auto& slot : m_aspProps)
        ReplaceProperty(slot, nullptr);
}

namespace
{
NiPropertyState* NewPropertyState()
{
    void* memory = g_memoryManager.Allocate(sizeof(NiPropertyState));
    return memory ? ::new (memory) NiPropertyState : nullptr;
}

void DestroyPropertyState(NiPropertyState* state)
{
    if (state) {
        state->~NiPropertyState();
        g_memoryManager.Deallocate(state);
    }
}
}

// @fnv 0x00a5e3a0
void NiNode::UpdatePropertiesUpward(NiPropertyState*& output)
{
    if (GetHasPropertyController())
        m_uFlags |= 0x40000u;
    else
        m_uFlags &= ~0x40000u;

    NiPropertyState* inherited = nullptr;
    if (m_pkParent)
        m_pkParent->UpdatePropertiesUpward(inherited);
    else
        inherited = NewPropertyState();

    // The upward walk modifies one state in place. At 00a5e415 the PC
    // compares the pointers before releasing ownership to its caller.
    PushLocalProperties(inherited, false, output);
    if (inherited != output)
        DestroyPropertyState(inherited);
}

// @fnv 0x00a5db60
void NiNode::UpdatePropertiesDownwardPass(NiPropertyState* parent)
{
    NiAVObject::UpdatePropertiesDownwardPass(parent);
    NiPropertyState* local = nullptr;
    PushLocalProperties(parent, true, local);
    for (unsigned i = 0; i < m_kChildren.m_usSize; ++i) {
        if (auto* child = m_kChildren.m_pBase[i].m_pObject)
            child->UpdatePropertiesDownwardPass(local);
    }
    if (local != parent)
        DestroyPropertyState(local);
}

// @fnv 0x00a5a040
void NiAVObject::UpdateProperties()
{
    NiPropertyState::ms_kPropertyLock.Lock(nullptr);
    NiPropertyState* state = nullptr;
    if (m_pkParent)
        m_pkParent->UpdatePropertiesUpward(state);
    else
        state = NewPropertyState();
    UpdatePropertiesDownwardPass(state);
    DestroyPropertyState(state);
    NiPropertyState::ms_kPropertyLock.Unlock();
}

// @fnv 0x00a5a430
void NiAVObject::PreAttachUpdateProperties(NiNode* eventualParent)
{
    m_pkParent = eventualParent;
    UpdateProperties();
    m_pkParent = nullptr;
}
