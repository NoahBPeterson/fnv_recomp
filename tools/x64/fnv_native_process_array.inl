// 0096a850..0096aca0. Logical ranges are [head, tail). A hole between
// ranges is available to the preceding level, not a slot to compact away.
#include "PROCESS_TYPE.h"
#include "MobileObjectProcessArray.h"
#include "fnv_native_tes_array.inl"

template class NiTPrimitiveArray<MobileObject*>;
template class NiTArray<MobileObject*, NiTMallocInterface<MobileObject*>>;

namespace {
bool ValidLevel(int level) { return level >= 0 && level < PROCESS_TYPE_PROCESS_TYPE_COUNT; }
}

void MobileObjectProcessArray::Init() {
    auto& slots = m_kMobileObjectArray;
    slots.SetSize(1000);
    slots.RemoveAll();
    slots.m_usSize = slots.m_usMaxSize;
    for (unsigned i = 0; i < 4; ++i)
        m_auiNextUpdateIndices[i] = m_auiProcessHeadIndices[i] = m_auiProcessTailIndices[i] = 0;
}

void MobileObjectProcessArray::GrowArraySize(int count) {
    auto& slots = m_kMobileObjectArray;
    if (count <= 0)
        return;
    slots.SetSize(unsigned(slots.m_usSize) + unsigned(count));
    slots.m_usSize = slots.m_usMaxSize;
}

unsigned MobileObjectProcessArray::GetSize() const { return m_auiProcessTailIndices[3]; }
unsigned MobileObjectProcessArray::GetSize() { return static_cast<const MobileObjectProcessArray&>(*this).GetSize(); }

unsigned MobileObjectProcessArray::GetHead(PROCESS_TYPE level) const {
    return ValidLevel(level) ? m_auiProcessHeadIndices[level] : 0;
}
unsigned MobileObjectProcessArray::GetTail(PROCESS_TYPE level) const {
    return ValidLevel(level) ? m_auiProcessTailIndices[level] : 0;
}
unsigned MobileObjectProcessArray::GetProcessLevelHead(int level) {
    return GetHead(static_cast<PROCESS_TYPE>(level));
}
unsigned MobileObjectProcessArray::GetProcessLevelTail(int level) {
    return GetTail(static_cast<PROCESS_TYPE>(level));
}
unsigned MobileObjectProcessArray::ProcessArray_GetProcessLevelHead(int level) { return GetProcessLevelHead(level); }
unsigned MobileObjectProcessArray::ProcessArray_GetProcessLevelTail(int level) { return GetProcessLevelTail(level); }

MobileObject* MobileObjectProcessArray::GetItem(unsigned index) const {
    return index < m_kMobileObjectArray.m_usSize ? m_kMobileObjectArray.m_pBase[index] : nullptr;
}
MobileObject* MobileObjectProcessArray::GetItem(unsigned index) {
    return static_cast<const MobileObjectProcessArray&>(*this).GetItem(index);
}
MobileObject* MobileObjectProcessArray::ProcessArray_GetItem(unsigned index) { return GetItem(index); }

PROCESS_TYPE MobileObjectProcessArray::GetProcessLevelFromIndex(unsigned index) const {
    for (int i = 0; i < 4; ++i)
        if (index >= m_auiProcessHeadIndices[i] && index < m_auiProcessTailIndices[i])
            return static_cast<PROCESS_TYPE>(i);
    return PROCESS_TYPE_PROCESS_TYPE_NONE;
}
int MobileObjectProcessArray::GetProcessLevelFromIndex(unsigned index) {
    return static_cast<const MobileObjectProcessArray&>(*this).GetProcessLevelFromIndex(index);
}

unsigned MobileObjectProcessArray::GetIndexFromObject(MobileObject* actor, PROCESS_TYPE level) const {
    // 0096abc0 starts at the selected head and searches through the low tail.
    if (actor && ValidLevel(level))
        for (unsigned i = GetHead(level); i < GetSize(); ++i)
            if (actor == GetItem(i))
                return i;
    return ~0u;
}
int MobileObjectProcessArray::GetIndexFromActor(MobileObject* actor, int level) {
    const unsigned i = GetIndexFromObject(actor, static_cast<PROCESS_TYPE>(level));
    return i == ~0u ? -1 : static_cast<int>(i);
}

void MobileObjectProcessArray::CheckNextUpdateBounds() {
    for (int i = 0; i < 4; ++i) {
        auto& cursor = m_auiNextUpdateIndices[i];
        if (cursor < m_auiProcessHeadIndices[i] || cursor >= m_auiProcessTailIndices[i])
            cursor = m_auiProcessHeadIndices[i];
    }
}

void MobileObjectProcessArray::AddActor(MobileObject* actor, int level) {
    if (!ValidLevel(level))
        return;
    auto& slots = m_kMobileObjectArray;
    auto& tail = m_auiProcessTailIndices[level];
    if (!slots.m_usSize)
        Init();
    // Reserve the spare slot before mutating any level, so failed allocation
    // cannot strand an actor halfway through a cascading insertion.
    if (tail + 1 >= slots.m_usSize)
        GrowArraySize(100);
    if (level < 3 && tail == m_auiProcessHeadIndices[level + 1]) {
        auto& head = m_auiProcessHeadIndices[level + 1];
        AddActor(GetItem(head), level + 1);
        ++head;
    }
    slots.SetAt(tail++, actor);
    CheckNextUpdateBounds();
}

void MobileObjectProcessArray::RemoveActor(unsigned index) {
    const int level = GetProcessLevelFromIndex(index);
    if (!ValidLevel(level))
        return;
    const unsigned last = --m_auiProcessTailIndices[level];
    if (index != last)
        m_kMobileObjectArray.SetAt(index, GetItem(last));
    m_kMobileObjectArray.SetAt(last, nullptr);
    CheckNextUpdateBounds();
}

void MobileObjectProcessArray::RemoveActor(MobileObject* actor, int level) {
    const int index = GetIndexFromActor(actor, level);
    if (index >= 0)
        RemoveActor(static_cast<unsigned>(index));
}
