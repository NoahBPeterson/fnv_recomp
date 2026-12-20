// Gamebryo 2.2 NiBackToFrontAccumulator
#include "../../../../include/NiStream.h"
#include "../../../../include/NiBackToFrontAccumulator.h"
#include "../../../../include/NiCamera.h"
#include "../../../../include/NiDefaultBound.h"
#include "../../../../include/NiGeometry.h"
#include "../../../../include/NiRenderer.h"
#include "../../../../include/NiTPointerAllocator.h"

#include <new>

void* NiMalloc(unsigned int size);
void NiFree(void*);

FNV_NI_LAYOUT_CHECK(AccumulatorSize, sizeof(NiAccumulator), 0xc, 0x18);
FNV_NI_LAYOUT_CHECK(AccumulatorCamera, offsetof(NiAccumulator, m_pkCamera), 8, 0x10);
FNV_NI_LAYOUT_CHECK(GeometryList, offsetof(NiBackToFrontAccumulator, m_kItems), 0xc, 0x18);
FNV_NI_LAYOUT_CHECK(GeometryItems, offsetof(NiBackToFrontAccumulator, m_ppkItems), 0x24, 0x40);
FNV_NI_LAYOUT_CHECK(GeometryDepths, offsetof(NiBackToFrontAccumulator, m_pfDepths), 0x28, 0x48);
FNV_NI_LAYOUT_CHECK(BackToFrontSize, sizeof(NiBackToFrontAccumulator), 0x30, 0x58);

// @fnv 0x00aa0f00
NiBackToFrontAccumulator::NiBackToFrontAccumulator()
    : m_kItemsToSortAndRender(nullptr), m_iNumItems(0), m_iMaxItems(0),
      m_ppkItems(nullptr), m_pfDepths(nullptr)
{
    // The last field is the iteration cursor, set by FinishAccumulating.
}

// PC 0x00aa0f30 is this destructor's compiler-generated deleting form.
// @fnv 0x00aa0dc0
NiBackToFrontAccumulator::~NiBackToFrontAccumulator()
{
    NiFree(m_ppkItems);
    NiFree(m_pfDepths);
    m_kItems.RemoveAll();
}

// PC list nodes (0x0043a010) are borrowed from the common 3-word pointer
// pool. Geometry pointers themselves are borrowed, never refcounted here.
void NiBackToFrontAccumulator::ItemList::AddTail(NiGeometry* geometry)
{
    NiTPointerAllocator<unsigned int> pool;
    auto* node = ::new (pool.Allocate()) ItemListNode{nullptr, m_pkTail, geometry};
    if (m_pkTail)
        m_pkTail->m_pkNext = node;
    else
        m_pkHead = node;
    m_pkTail = node;
    ++m_kItemCount.m_uiCount;
}

void NiBackToFrontAccumulator::ItemList::RemoveAll()
{
    NiTPointerAllocator<unsigned int> pool;
    while (m_pkHead)
    {
        auto* node = m_pkHead;
        m_pkHead = node->m_pkNext;
        if (m_pkHead)
            m_pkHead->m_pkPrev = nullptr;
        else
            m_pkTail = nullptr;
        node->m_element = nullptr;
        pool.Deallocate(node);
        --m_kItemCount.m_uiCount;
    }
}

// Returns the median of the three values at indices left, mid and right in the array.
// @fnv 0x00aa0a20
// pdb: NiKeyBasedInterpolator::FillDerivedValues | NiKeyBasedInterpolator.obj | debug, object-file run extension, low
// pdb params: usChannel
// pdb locals: uiNumKeys, pkKeys, ucSize, pDerived, eType
float NiBackToFrontAccumulator::GetPivotValue(int left, int right)
{
    int mid = (left + right) >> 1;
    if (m_pfDepths[left] < m_pfDepths[mid])
    {
        if (m_pfDepths[mid] < m_pfDepths[right])
            return m_pfDepths[mid];
        if (m_pfDepths[left] < m_pfDepths[right])
            return m_pfDepths[right];
        return m_pfDepths[left];
    }
    if (m_pfDepths[left] < m_pfDepths[right])
        return m_pfDepths[left];
    if (m_pfDepths[mid] < m_pfDepths[right])
        return m_pfDepths[right];
    return m_pfDepths[mid];
}

// @fnv 0x00aa0b40
// pdb: NiBackToFrontAccumulator::FinishAccumulating | NiBackToFrontAccumulator.obj | debug, object-file run extension, low
// pdb locals: pkItem, pkRenderer
void NiBackToFrontAccumulator::QuickSort(int left, int right)
{
    if (right > left)
    {
        int iLeft = left - 1;
        int i = right + 1;
        float pivot = GetPivotValue(left, right);
        for (;;)
        {
            do
            {
                --i;
            } while (m_pfDepths[i] > pivot);
            do
            {
                ++iLeft;
            } while (m_pfDepths[iLeft] < pivot);
            if (iLeft >= i)
                break;
            NiGeometry* item = m_ppkItems[iLeft];
            m_ppkItems[iLeft] = m_ppkItems[i];
            m_ppkItems[i] = item;
            float fTempDepth = m_pfDepths[iLeft];
            m_pfDepths[iLeft] = m_pfDepths[i];
            m_pfDepths[i] = fTempDepth;
        }
        if (i == right)
            QuickSort(left, i - 1);
        else
        {
            QuickSort(left, i);
            QuickSort(i + 1, right);
        }
    }
}

// @fnv 0x00aa0ae0
bool NiBackToFrontAccumulator::IsEqual(NiObject* object) const
{
    return NiObject::IsEqual(object);
}

// @fnv 0x00aa0e50
const NiRTTI* NiBackToFrontAccumulator::GetRTTI() const
{
    return &ms_kRTTI;
}

// @fnv 0x00aa0d00
void NiBackToFrontAccumulator::FinishAccumulating()
{
    auto* renderer = NiRenderer::ms_pRenderer;
    if (!renderer)
        return;

    Sort();
    m_iCurrItem = m_iNumItems;
    while (m_iCurrItem)
    {
        auto* item = m_ppkItems[--m_iCurrItem];
        if (!item)
            break;
        item->RenderImmediate(renderer);
    }
    m_kItems.RemoveAll();
    NiAccumulator::FinishAccumulating();
}

// @fnv 0x00aa0f50
NiObject* NiBackToFrontAccumulator::MakeClone(CloningProcess& cloning)
{
    auto* copy = new NiBackToFrontAccumulator;
    CopyMemberData(copy, cloning);
    return copy;
}

// 0x00aa0ac0 -> 0x00a88a40 -> 0x00a5d610
// @fnv 0x00aa0ac0
void NiBackToFrontAccumulator::LoadBinary(NiStream& stream)
{
    NiObject::LoadBinary(stream);
}

// @fnv 0x00aa0c00
void NiBackToFrontAccumulator::Sort()
{
    SortItems(false, false);
}

void NiBackToFrontAccumulator::SortItems(bool interfaceSort, bool closestPoint)
{
    if (!m_kItemsToSortAndRender)
        m_kItemsToSortAndRender = &m_kItems;

    m_iNumItems = m_kItemsToSortAndRender->m_kItemCount.m_uiCount;
    if (!m_iNumItems)
        return;
    if (m_iNumItems > m_iMaxItems)
    {
        NiFree(m_ppkItems);
        m_iMaxItems = m_iNumItems;
        m_ppkItems = static_cast<NiGeometry**>(NiMalloc(m_iMaxItems * sizeof(*m_ppkItems)));
        NiFree(m_pfDepths);
        m_pfDepths = static_cast<float*>(NiMalloc(m_iMaxItems * sizeof(*m_pfDepths)));
    }

    const auto& rotation = m_pkCamera->m_kWorld.m_Rotate.m_pEntry;
    auto* node = m_kItemsToSortAndRender->m_pkHead;
    for (int i = 0; i < m_iNumItems; ++i)
    {
        auto* item = m_ppkItems[i] = node->m_element;
        node = node->m_pkNext;
        if (interfaceSort)
        {
            // 0x00a9b601: the UI's depth value is world translation Y (+0x90).
            m_pfDepths[i] = item->m_kWorld.m_Translate.y;
            continue;
        }
        const auto& bound = static_cast<const NiAVObject&>(*item).GetBoundingVolume();
        const auto& center = bound.m_kCenter;
        m_pfDepths[i] = center.x * rotation[0][0] + center.y * rotation[1][0] + center.z * rotation[2][0];
        if (closestPoint)
            m_pfDepths[i] -= bound.m_fRadius;
    }
    QuickSort(0, m_iNumItems - 1);
}

// @fnv 0x00aa0e60
void NiBackToFrontAccumulator::RegisterObjectArray(NiVisibleArray* array)
{
    const VisibleGeometryRange visible(array);
    for (unsigned i = 0; i < visible.count; ++i)
        m_kItems.AddTail(visible.items[i]);
}
