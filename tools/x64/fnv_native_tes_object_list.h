#pragma once

class TESObject;

// Retail TESObjectList (the matcher calls it TESFormList). It owns the
// objects in the chain, not separately allocated list nodes.
class TESFormList
{
public:
    explicit TESFormList(int);
    ~TESFormList();
    TESFormList(const TESFormList&) = delete;
    TESFormList& operator=(const TESFormList&) = delete;

    TESObject* GetFirst();
    TESObject* AddToObjectList(TESObject*);
    TESObject* InsertObjectAfter(TESObject* after, TESObject* object);
    void RemoveNode(TESObject*);
    void Clear();

private:
    unsigned m_uiObjectCount;
    TESObject* m_pFirstObject;
    TESObject* m_pLastObject;
    void* pOwner;
};
