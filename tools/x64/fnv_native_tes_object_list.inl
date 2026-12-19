#include <new>

// 0x0050f8c0, 0x0050f930. These links belong to the TESObject base,
// including for forms whose dynamic type is not TESBoundObject.
TESObject::TESObject() : m_parentList(nullptr), m_previousObject(nullptr), m_nextObject(nullptr) {}

TESObject::~TESObject()
{
    if (m_parentList)
        m_parentList->RemoveNode(this);
}

TESObject* __fastcall TESObject_TESObject(TESObject* storage)
{
    return ::new (storage) TESObject();
}

void TESObject::SetParentList(TESFormList* list) { m_parentList = list; }
TESFormList* TESObject::GetParentList() { return m_parentList; }
void TESObject::nod_SetPrev(TESObject* object) { m_previousObject = object; }
void TESObject::nod_SetNext(TESObject* object) { m_nextObject = object; }
TESObject* TESObject::nod_GetPrev() { return m_previousObject; }
TESObject* TESObject::nod_GetNext() { return m_nextObject; }
TESObject* TESObject::GetNext() { return m_nextObject; }

TESFormList::TESFormList(int)
    : m_uiObjectCount(0), m_pFirstObject(nullptr), m_pLastObject(nullptr), pOwner(nullptr)
{
}

TESFormList::~TESFormList() { Clear(); }
TESObject* TESFormList::GetFirst() { return m_pFirstObject; }

// 0x005101e0, 0x005102b0. A null predecessor is used for an empty list.
TESObject* TESFormList::InsertObjectAfter(TESObject* after, TESObject* object)
{
    object->nod_SetPrev(after);
    object->nod_SetNext(after ? after->nod_GetNext() : nullptr);
    if (auto* next = object->nod_GetNext())
        next->nod_SetPrev(object);
    else
        m_pLastObject = object;
    if (after)
        after->nod_SetNext(object);
    else
        m_pFirstObject = object;
    ++m_uiObjectCount;
    object->SetParentList(this);
    return object;
}

TESObject* TESFormList::AddToObjectList(TESObject* object) { return InsertObjectAfter(m_pLastObject, object); }

// 0x00510130. Object destruction detaches itself before TESForm cleanup.
void TESFormList::RemoveNode(TESObject* object)
{
    auto* previous = object->nod_GetPrev();
    auto* next = object->nod_GetNext();
    if (object == m_pFirstObject)
        m_pFirstObject = next;
    if (object == m_pLastObject)
        m_pLastObject = previous;
    if (previous)
        previous->nod_SetNext(next);
    if (next)
        next->nod_SetPrev(previous);
    object->SetParentList(nullptr);
    --m_uiObjectCount;
}

// 0x005102e0. Walk backwards; delete through the object's real vtable.
void TESFormList::Clear()
{
    while (auto* tail = m_pLastObject)
    {
        auto* previous = tail->nod_GetPrev();
        delete tail;
        m_pLastObject = previous;
    }
    m_pFirstObject = nullptr;
    m_uiObjectCount = 0;
}
