#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "NiSequence.h"
#include "NiBinaryStream.h"
#include "NiRTTI.h"
#include "NiRefObject_inline.h"
#include "NiResizePointerArray.h"
#include "NiStream.h"
#include "NiTNewInterface.h"
#include "fnv_native_tes_array.inl"
#include "NiTextKeyExtraData.h"
#include "NiTransformController.h"
#include <cstring>

const NiRTTI NiSequence::ms_RTTI("NiSequence", &NiObject::ms_RTTI);

using ControllerRef = NiPointer<NiTransformController>;
using ControllerSlots = NiTArray<ControllerRef, NiTNewInterface<ControllerRef>>;

// The controller array (unlike raw name storage) carries an element
// count cookie and releases references in reverse order on delete[].
template<> ControllerRef* NiTNewInterface<ControllerRef>::Allocate(unsigned n) { return new ControllerRef[n]; }

// @fnv 0x00a47600
template<> void NiTNewInterface<ControllerRef>::Deallocate(ControllerRef* slots) { delete[] slots; }

// PC A47770 also serves other NiPointer specializations. Truncate before
// reallocating, then hold the surviving references across delete[].
template<> void ControllerSlots::SetSize(unsigned capacity)
{
    if (capacity == m_usMaxSize)
        return;
    if (capacity < m_usSize)
    {
        for (unsigned i = capacity; i < m_usSize; ++i)
            if (m_pBase[i].m_pObject)
            {
                m_pBase[i] = nullptr;
                --m_usESize;
            }
        m_usSize = static_cast<unsigned short>(capacity);
    }
    ControllerRef* old = m_pBase;
    m_usMaxSize = static_cast<unsigned short>(capacity);
    m_pBase = capacity ? NiTNewInterface<ControllerRef>::Allocate(m_usMaxSize) : nullptr;
    for (unsigned i = 0; i < m_usSize; ++i)
        m_pBase[i] = old[i];
    NiTNewInterface<ControllerRef>::Deallocate(old);
}

// @fnv 0x00a47470
template void ControllerSlots::SetAt(unsigned, const ControllerRef&);

template<class T, class Alloc>
static T TakeSlot(NiTArray<T, Alloc>& slots, unsigned i)
{
    if (i >= slots.m_usSize)
        return T{};
    T entry = slots.m_pBase[i];
    slots.m_pBase[i] = nullptr;
    if (entry)
        --slots.m_usESize;
    if (i + 1 == slots.m_usSize)
        --slots.m_usSize;
    return entry;
}

// @fnv 0x00a47540
template<> ControllerRef ControllerSlots::RemoveAt(unsigned i) { return TakeSlot(*this, i); }

static char* CopySequenceName(const char* name)
{
    const unsigned bytes = static_cast<unsigned>(std::strlen(name) + 1);
    char* copy = static_cast<char*>(_NiMalloc_00aa1070(bytes));
    strcpy_s(copy, bytes, name);
    return copy;
}

// @fnv 0x00a47bd0
NiSequence::NiSequence(const char* name, unsigned initial, unsigned grow)
{
    m_pcName = name ? CopySequenceName(name) : nullptr;
    NiResizePointerArray(m_kStringArray, initial);
    m_kStringArray.SetGrowBy(grow);
    m_kControllers.SetSize(initial);
    m_kControllers.SetGrowBy(grow);
    m_uiSequenceValue = 0;
}

// @fnv 0x00a478f0
// @fnv 0x00a47cc0 (scalar deleting destructor)
NiSequence::~NiSequence()
{
    _NiFree_00aa10f0(m_pcName);
    for (unsigned i = 0; i < m_kControllers.GetSize(); ++i)
    {
        m_kControllers.RemoveAt(i);
        _NiFree_00aa10f0(TakeSlot(m_kStringArray, i));
    }
}

// @fnv 0x00a47a10
const NiRTTI* NiSequence::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a47f20
NiObject* NiSequence::CreateObject() { return new NiSequence; }

// @fnv 0x00a473d0
void NiSequence::SetName(const char* name)
{
    _NiFree_00aa10f0(m_pcName);
    m_pcName = nullptr;
    if (name)
        m_pcName = CopySequenceName(name);
}

// @fnv 0x00a47420
void NiSequence::SetTextKeyData(NiTextKeyExtraData* keys) { m_spTextKeyData = keys; }

// @fnv 0x00a47a20
unsigned NiSequence::AddNameControllerPair(const char* name, NiTransformController* controller)
{
    const unsigned index = m_kStringArray.GetSize();
    char* copy = CopySequenceName(name);
    if (index >= m_kStringArray.GetAllocatedSize())
        NiResizePointerArray(m_kStringArray, index + m_kStringArray.GetGrowBy());
    m_kStringArray.SetAt(index, copy);
    m_kControllers.SetAtGrow(index, controller);
    return index;
}

// @fnv 0x00a47660
void NiSequence::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
    m_pcName = nullptr;
    stream.ReadStreamString(m_pcName);
    unsigned width = sizeof(unsigned);
    stream.m_pkIstr->BinaryRead(&m_uiSequenceValue, width, &width, 1);
    stream.ReadLinkID(); // text keys, followed by one ID per name (including nulls)
    unsigned count;
    stream.m_pkIstr->BinaryRead(&count, width, &width, 1);
    NiResizePointerArray(m_kStringArray, count);
    for (unsigned i = 0; i < count; ++i)
    {
        char* key = nullptr;
        stream.ReadStreamString(key);
        m_kStringArray.SetAt(i, key);
        stream.ReadLinkID();
    }
}

// @fnv 0x00a47ae0
void NiSequence::LinkObject(NiStream& stream)
{
    NiObject::LinkObject(stream);
    m_spTextKeyData = static_cast<NiTextKeyExtraData*>(stream.GetLoadedObject());
    m_kControllers.SetSize(m_kStringArray.GetSize());
    for (unsigned i = 0; i < m_kStringArray.GetSize(); ++i)
        m_kControllers.SetAt(i, static_cast<NiTransformController*>(stream.GetLoadedObject()));
}
