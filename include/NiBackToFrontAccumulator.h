#pragma once

#include "NiAccumulator.h"
#include "NiTListItem.h"
#include "NiVisibleGeometryRange.h"

// pdb: class NiBackToFrontAccumulator, size 0x30, bases: NiAccumulator, 7 members
class NiBackToFrontAccumulator : public NiAccumulator
{
  public:
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;
    NiBackToFrontAccumulator();
    virtual ~NiBackToFrontAccumulator();

    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void FinishAccumulating() override;
    void RegisterObjectArray(NiVisibleArray* array) override;
    virtual void Sort();

    void QuickSort(int, int);
    float GetPivotValue(int, int);
    NiBackToFrontAccumulator& operator=(const NiBackToFrontAccumulator&);

    struct ItemList
    {
        using ItemListNode = NiTListItem<NiGeometry*>;
        ItemList()
        {
            m_kItemCount.m_uiCount = 0;
            m_pkHead = 0;
            m_pkTail = 0;
        }
        ItemListNode* m_pkHead;
        ItemListNode* m_pkTail;
        struct Allocator
        {
            unsigned int m_uiCount;
        } m_kItemCount;
        void AddTail(NiGeometry* item);
        void RemoveAll();
    };

    using VisibleGeometryRange = NiVisibleGeometryRange;
    void SortItems(bool interfaceSort, bool closestPoint);
    ItemList m_kItems;
    ItemList* m_kItemsToSortAndRender;
    int m_iNumItems;
    int m_iMaxItems;
    NiGeometry** m_ppkItems;
    float* m_pfDepths;
    int m_iCurrItem;
};
