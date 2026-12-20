// Included by fnv_native_scene_stream.cpp. The PC constructor uses
// NiAVObject and 0x00869680 (NiTObjectArray with growth 1), not a copied vtable.
#include "fnv_startup_scene.h"
#include "NiRTTI.h"
#include "NiSceneTypes.h"
#include "NiBillboardNode.h"

namespace {
using ChildPointer = NiPointer<NiAVObject>;
using ChildArrayBase = NiTArray<ChildPointer, NiTNewInterface<ChildPointer>>;
}

const NiRTTI FnvStartup::NiAVObjectRTTI("NiAVObject", &FnvStartup::NiObjectNETRTTI);
const NiRTTI NiNode::ms_kRTTI("NiNode", &FnvStartup::NiAVObjectRTTI);
const NiRTTI* NiNode::GetRTTI() const { return &ms_kRTTI; }

// 00fb5930 / 00fb5b30 / 00fb5cb0 / 00fb6590, then the two node types
// 00fb62c0 / 00fb5cd0. The descriptors, not their name fields, are keys.
namespace NiSceneTypes {
const NiRTTI DynamicEffect("NiDynamicEffect", &FnvStartup::NiAVObjectRTTI);
const NiRTTI Light("NiLight", &DynamicEffect);
const NiRTTI DirectionalLight("NiDirectionalLight", &Light);
const NiRTTI PointLight("NiPointLight", &Light);
const NiRTTI SpotLight("NiSpotLight", &PointLight);
const NiRTTI AmbientLight("NiAmbientLight", &Light);
const NiRTTI SwitchNode("NiSwitchNode", &NiNode::ms_kRTTI);
}
const NiRTTI NiBillboardNode::ms_kRTTI("NiBillboardNode", &NiNode::ms_kRTTI);

template<> ChildArrayBase::NiTArray(unsigned capacity, unsigned growth)
    : m_pBase(nullptr), m_usMaxSize(static_cast<unsigned short>(capacity)),
      m_usSize(0), m_usESize(0), m_usGrowBy(static_cast<unsigned short>(growth))
{
    if (m_usMaxSize)
        m_pBase = new ChildPointer[m_usMaxSize];
}
template<> ChildArrayBase::~NiTArray() { delete[] m_pBase; }
template<> NiTObjectArray<ChildPointer>::NiTObjectArray(unsigned capacity, unsigned growth)
    : ChildArrayBase(capacity, growth) {}

NiNode::NiNode(unsigned short capacity) : m_kChildren(capacity, 1) {}

// PC 00a5dc80: each child clones directly; only properties use the shared-clone lookup.
// Replace through the virtual so switch nodes can reset their per-child revisions.
void NiNode::CopyMemberData(NiNode* target, CloningProcess& process)
{
    NiAVObject::CopyMembers_00a5ac90(target, process);
    for (unsigned int i = 0; i < m_kChildren.m_usSize; ++i)
    {
        NiAVObject* child = m_kChildren.m_pBase[i].m_pObject;
        if (child)
        {
            NiAVObject* clone = static_cast<NiAVObject*>(child->MakeClone(process));
            target->ReplaceNthObject(i, clone);
        }
    }
}

// @fnv 0x00a5efa0
NiObject* NiNode::MakeClone(CloningProcess& process)
{
    auto* copy = new NiNode(0);
    CopyMemberData(copy, process);
    return copy;
}

NiObject* NiNode_CreateObject() { return new NiNode(0); }

NiNode::~NiNode()
{
    for (unsigned i = 0; i < m_kChildren.m_usSize; ++i)
        if (auto* child = m_kChildren.m_pBase[i].m_pObject)
            child->m_pkParent = nullptr;
    // The child array's destructor releases each reference and the allocation.
}

template<> void ChildArrayBase::SetSize(unsigned requested)
{
    if (requested == m_usMaxSize || requested > 0xffffu)
        return;
    const auto capacity = static_cast<unsigned short>(requested);
    const auto size = capacity < m_usSize ? capacity : m_usSize;
    auto* entries = capacity ? new ChildPointer[capacity] : nullptr;
    unsigned short count = 0;
    for (unsigned i = 0; i < size; ++i)
    {
        entries[i] = m_pBase[i];
        if (entries[i].m_pObject)
            ++count;
    }
    delete[] m_pBase;
    m_pBase = entries;
    m_usMaxSize = capacity;
    m_usSize = size;
    m_usESize = count;
}

// 004dffa0: clear references in order, retaining the allocation. Unlike
// individual detachment this does not touch a surviving child's parent.
template<> void ChildArrayBase::RemoveAll()
{
    for (unsigned i = 0; i < m_usSize; ++i)
        m_pBase[i] = static_cast<NiAVObject*>(nullptr);
    m_usSize = 0;
    m_usESize = 0;
}

// @fnv 0x004def90
void NiNode::NiNode_RemoveAllChildren()
{
    m_kChildren.RemoveAll();
}

// The PC child array has separate upper-bound and occupied-slot counts.
// Keep the specializations here with SetSize so the scene library owns them
// even when the game's alternate header units are compiled too.
// @fnv 0x004b0310
template<> void ChildArrayBase::SetAt(unsigned index, const ChildPointer& value)
{
    if (index >= m_usSize)
    {
        m_usSize = static_cast<unsigned short>(index + 1);
        if (value.m_pObject)
            ++m_usESize;
    }
    else if (value.m_pObject && !m_pBase[index].m_pObject)
        ++m_usESize;
    else if (!value.m_pObject && m_pBase[index].m_pObject)
        --m_usESize;
    m_pBase[index] = value;
}

// @fnv 0x004b02d0
template<> unsigned ChildArrayBase::SetAtGrow(unsigned index, const ChildPointer& value)
{
    if (index >= 0xffffu)
        return ~0u;
    if (index >= m_usMaxSize)
    {
        const unsigned step = m_usGrowBy ? m_usGrowBy : 1u;
        SetSize(index + step < 0xffffu ? index + step : 0xffffu);
    }
    SetAt(index, value);
    return index;
}

// @fnv 0x004afc50
template<> unsigned ChildArrayBase::Add(const ChildPointer& value)
{
    return SetAtGrow(m_usSize, value);
}

// @fnv 0x00a5eb20
template<> unsigned ChildArrayBase::AddFirstEmpty(const ChildPointer& value)
{
    if (!value.m_pObject)
        return ~0u;
    for (unsigned i = 0; i < m_usSize; ++i)
        if (!m_pBase[i].m_pObject)
        {
            SetAt(i, value);
            return i;
        }
    return Add(value);
}

// @fnv 0x00869260
template<> ChildPointer ChildArrayBase::RemoveAt(unsigned index)
{
    if (index >= m_usSize)
        return ChildPointer();
    ChildPointer value(m_pBase[index]);
    m_pBase[index] = static_cast<NiAVObject*>(nullptr);
    if (value.m_pObject)
        --m_usESize;
    if (index + 1 == m_usSize)
        --m_usSize; // Don't compact earlier holes.
    return value;
}

// @fnv 0x00a59d00
void NiAVObject::AssignParent(NiNode* parent)
{
    if (m_pkParent)
        m_pkParent->RemoveObject(this);
    m_pkParent = parent;
}

// @fnv 0x00a5ed10
void NiNode::AttachChildInAvailableSlot(NiAVObject* child, bool firstAvailable)
{
    if (!child)
        return;
    // The previous parent can hold the only reference. Even reattaching
    // to the same parent detaches before choosing a free slot.
    ChildPointer hold(child);
    child->AssignParent(this);
    if (firstAvailable)
        m_kChildren.AddFirstEmpty(ChildPointer(child));
    else
        m_kChildren.Add(ChildPointer(child));
}

// @fnv 0x00a5ebe0
template<> unsigned ChildArrayBase::InsertAt(unsigned index, const ChildPointer& value)
{
    if (!value.m_pObject || index >= 0xffffu || m_usSize == 0xffffu)
        return ~0u;
    // Shift through holes too. The first store can reallocate the buffer,
    // so retain each source before computing the destination.
    for (unsigned i = m_usSize; i > index; --i)
    {
        ChildPointer next(m_pBase[i - 1]);
        SetAtGrow(i, next);
    }
    return SetAtGrow(index, value);
}

// @fnv 0x00a5edc0
void NiNode::AddObjectAt(unsigned index, NiAVObject* child)
{
    if (!child || index >= 0xffffu || m_kChildren.m_usSize == 0xffffu)
        return;
    ChildPointer hold(child);
    child->AssignParent(this);
    m_kChildren.InsertAt(index, ChildPointer(child));
}

// Slots 57, 59 and 61 return a retained pointer and release any earlier result.
void NiNode::AssignChildResult(NiAVObject** removed, const ChildPointer& retained)
{
    if (removed && *removed != retained.m_pObject)
    {
        if (*removed)
            (*removed)->NiRefObject::DecRefCount();
        *removed = retained.m_pObject;
        if (*removed)
            (*removed)->NiRefObject::IncRefCount();
    }
}

void NiNode::DetachChildAt(unsigned index, NiAVObject** removed)
{
    auto& children = m_kChildren;
    ChildPointer retained;
    if (index < children.m_usSize && children.m_pBase[index].m_pObject)
    {
        retained = children.m_pBase[index];
        retained->m_pkParent = nullptr;
        children.RemoveAt(index);
    }
    AssignChildResult(removed, retained);
}

// @fnv 0x00a5e780
void NiNode::RemoveObject2(NiAVObject* child, NiAVObject** removed)
{
    unsigned index = 0;
    while (index < m_kChildren.m_usSize && m_kChildren.m_pBase[index].m_pObject != child)
        ++index;
    DetachChildAt(index, removed);
}

// @fnv 0x00a5d8f0
void NiNode::RemoveObject(NiAVObject* child)
{
    ChildPointer removed;
    RemoveObject2(child, &removed.m_pObject);
}

// @fnv 0x00a5e690
void NiNode::RemoveNthObject2(unsigned index, NiAVObject** removed)
{
    DetachChildAt(index, removed);
}

// @fnv 0x00a5d8a0
void NiNode::RemoveNthObject(unsigned index)
{
    ChildPointer removed;
    RemoveNthObject2(index, &removed.m_pObject);
}

// @fnv 0x00a5ee30
void NiNode::ReplaceNthObject2(unsigned index, NiAVObject* child, NiAVObject** removed)
{
    if (index >= 0xffffu)
        return;
    // Decide whether to grow before assigning the new parent. AssignParent
    // may detach another slot on this very node. Clear the previous parent
    // first so setting a slot to its current child does not detach it.
    const bool grow = index >= m_kChildren.m_usSize;
    ChildPointer previous;
    if (!grow)
    {
        previous = m_kChildren.m_pBase[index];
        if (previous.m_pObject)
            previous->m_pkParent = nullptr;
    }
    if (child)
        child->AssignParent(this);
    if (grow)
        m_kChildren.SetAtGrow(index, ChildPointer(child));
    else
        m_kChildren.SetAt(index, ChildPointer(child));
    AssignChildResult(removed, previous);
}

// @fnv 0x00a93ea0
void NiNode::ReplaceNthObject(unsigned index, NiAVObject* child)
{
    ChildPointer removed;
    ReplaceNthObject2(index, child, &removed.m_pObject);
}
