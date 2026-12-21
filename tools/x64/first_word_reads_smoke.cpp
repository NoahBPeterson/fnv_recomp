#include <cassert>
#include <cstddef>
#include "BSSimpleList.h"
#include "InventoryStackRecord.h"
#include "BSSoundHandle.h"
#include "accessor_bodies.inl"

static_assert(sizeof(BSSoundHandle) == 12 && offsetof(BSSoundHandle, iSoundID) == 0);
static_assert(sizeof(InventoryStackRecord) == 12 && offsetof(InventoryStackRecord, pExtraObjectList) == 0);

int main()
{
    InventoryStackRecord record;
    record.iNumber = -17;
    assert(record.GetExtraObjectList() == nullptr);
    auto* list = new BSSimpleList<ExtraDataList*>();
    record.pExtraObjectList = list;
    assert(record.GetExtraObjectList() == list);
    assert(record.iNumber == -17 && record.pContainerObj == nullptr);

    BSSoundHandle a, b;
    assert(a.GetID() == 0xffffffffu && a == b);
    a.iSoundID = 0x80000001u;
    a.bAssumeSuccess = true;
    a.eState = BSSoundHandle::ASSUMED_STATE_PLAYING;
    assert(a != b && !(a == b));
    assert(a == 0x80000001u && a != 1u);
    b.iSoundID = a.GetID();
    assert(a == b && !(a != b));
    assert(a.bAssumeSuccess && a.eState == BSSoundHandle::ASSUMED_STATE_PLAYING);
}
