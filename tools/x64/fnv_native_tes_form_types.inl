// Retail TESForm::GetFormTypeFromString (0x00486890). In the game,
// TESForm's first constructor converted the names to FourCCs at runtime.
// The native port can use the same table without waiting for that constructor.
#include "fnv_tes_metadata.h"
#include "fnv_native_allocator.h"
#include <cstring>
#include <new>
#include "NiTPointerAllocator.h"

namespace {
unsigned liveForms;
constexpr char kFormNames[][5] = {
    "NONE", "TES4", "GRUP", "GMST", "TXST", "MICN", "GLOB", "CLAS",
    "FACT", "HDPT", "HAIR", "EYES", "RACE", "SOUN", "ASPC", "SKIL",
    "MGEF", "SCPT", "LTEX", "ENCH", "SPEL", "ACTI", "TACT", "TERM",
    "ARMO", "BOOK", "CLOT", "CONT", "DOOR", "INGR", "LIGH", "MISC",
    "STAT", "SCOL", "MSTT", "PWAT", "GRAS", "TREE", "FLOR", "FURN",
    "WEAP", "AMMO", "NPC_", "CREA", "LVLC", "LVLN", "KEYM", "ALCH",
    "IDLM", "NOTE", "COBJ", "PROJ", "LVLI", "WTHR", "CLMT", "REGN",
    "NAVI", "CELL", "REFR", "ACHR", "ACRE", "PMIS", "PGRE", "PBEA",
    "PFLA", "WRLD", "LAND", "NAVM", "TLOD", "DIAL", "INFO", "QUST",
    "IDLE", "PACK", "CSTY", "LSCR", "LVSP", "ANIO", "WATR", "EFSH",
    "TOFT", "EXPL", "DEBR", "IMGS", "IMAD", "FLST", "PERK", "BPTD",
    "ADDN", "AVIF", "RADS", "CAMS", "CPTH", "VTYP", "IPCT", "IPDS",
    "ARMA", "ECZN", "MESG", "RGDL", "DOBJ", "LGTM", "MUSC", "IMOD",
    "REPU", "PCBE", "RCPE", "RCCT", "CHIP", "CSNO", "LSCT", "MSET",
    "ALOC", "CHAL", "AMEF", "CCRD", "CMNY", "CDCK", "DEHY", "HUNG",
    "SLPD",
};
static_assert(sizeof kFormNames / sizeof kFormNames[0] == 121, "Retail form types");
}

namespace FnvTES {
unsigned FormTag(unsigned type)
{
    if (!type || type >= sizeof kFormNames / sizeof kFormNames[0])
        return 0;
    const auto& name = kFormNames[type];
    return Tag(name[0], name[1], name[2], name[3]);
}
}

int __cdecl FindFormEnumIndex(unsigned tag)
{
    for (unsigned i = 1; i < sizeof kFormNames / sizeof kFormNames[0]; ++i)
    {
        if (tag == FnvTES::FormTag(i))
            return static_cast<int>(i);
    }
    return 0;
}

// 0x0084e3a0 is a folded x86 field load. The form ID itself is 32-bit.
unsigned TESForm::GetFormID() { return iFormID; }
unsigned TESForm::GetFormID() const { return iFormID; }
bool TESForm::IsTemporary() const { return (iFormFlags & 0x4000) != 0; } // 0x004077c0
bool TESForm::IsDeleted() const { return (iFormFlags & 0x20) != 0; } // 0x00440d80
int TESForm::GetFormType() { return cFormType; } // 0x00401170

NiTPointerMap<unsigned, TESForm*>* TESForm::ms_pFormIDMap = nullptr;
BSTCaseInsensitiveStringMap<TESForm*>* TESForm::ms_pEditorIDMap = nullptr;
NiTLargePrimitiveArray<TESForm*>* TESForm::ms_pAllForms = nullptr;

using FormNode = NiTMapItem<unsigned, TESForm*>;
using NumericFormMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, unsigned, TESForm*>;

// 0x00486990: one bucket pointer per entry (the retail multiply by
// four is sizeof a pointer on that target).
template<>
NumericFormMapBase::NiTMapBase(unsigned buckets)
    : m_uiHashSize(buckets), m_ppkHashTable(nullptr), m_kItemCount{}
{
    const size_t bytes = size_t(buckets) * sizeof *m_ppkHashTable;
    if (!bytes)
        return;
    m_ppkHashTable = static_cast<FormNode**>(FnvMemory::Allocate(bytes, alignof(FormNode*)));
    if (!m_ppkHashTable)
        throw std::bad_alloc();
    std::memset(m_ppkHashTable, 0, bytes);
}

template<> unsigned NumericFormMapBase::KeyToHashIndex(unsigned key) const { return key % m_uiHashSize; }
template<> bool NumericFormMapBase::IsKeysEqual(unsigned a, unsigned b) const { return a == b; }
template<> void NumericFormMapBase::SetValue(FormNode* node, unsigned id, TESForm* form)
{
    node->m_key = id;
    node->m_val = form;
}
template<> void NumericFormMapBase::ClearValue(FormNode*) {} // Retail 0x004534f0, no owned key/value.
template<> FormNode* NiTPointerMap<unsigned, TESForm*>::NewItem()
{
    static_assert(sizeof(FormNode) <= 3 * sizeof(void*), "Form node fits Gamebryo pointer pool");
    return ::new (m_kItemCount.Allocate()) FormNode{};
}
template<> void NiTPointerMap<unsigned, TESForm*>::DeleteItem(FormNode* node)
{
    node->~FormNode();
    m_kItemCount.Deallocate(node);
}

// 0x00853130 walks the native hash chain using the map's key policy.
template<>
bool NiTMapBase<NiTPointerAllocator<unsigned>, unsigned, TESForm*>::GetAt(unsigned key, TESForm*& form) const
{
    if (!m_uiHashSize || !m_ppkHashTable)
        return false;
    for (const auto* item = m_ppkHashTable[KeyToHashIndex(key)]; item; item = item->m_pkNext)
        if (IsKeysEqual(key, item->m_key))
        {
            form = item->m_val;
            return true;
        }
    return false;
}

template<>
void NiTMapBase<NiTPointerAllocator<unsigned>, unsigned, TESForm*>::SetAt(unsigned key, TESForm* form)
{
    const unsigned index = KeyToHashIndex(key);
    auto*& head = m_ppkHashTable[index];
    for (auto* item = head; item; item = item->m_pkNext)
        if (IsKeysEqual(key, item->m_key))
        {
            item->m_val = form;
            return;
        }
    auto* item = NewItem();
    SetValue(item, key, form);
    item->m_pkNext = head;
    head = item;
    ++m_kItemCount.m_uiCount;
}

template<>
bool NiTMapBase<NiTPointerAllocator<unsigned>, unsigned, TESForm*>::RemoveAt(unsigned key)
{
    auto** link = &m_ppkHashTable[KeyToHashIndex(key)];
    while (auto* item = *link)
    {
        if (IsKeysEqual(key, item->m_key))
        {
            *link = item->m_pkNext;
            ClearValue(item);
            DeleteItem(item);
            --m_kItemCount.m_uiCount;
            return true;
        }
        link = &item->m_pkNext;
    }
    return false;
}

// 0x00438af0. Keys and nodes are owned by the map; forms are not.
template<>
void NiTMapBase<NiTPointerAllocator<unsigned>, unsigned, TESForm*>::RemoveAll()
{
    for (unsigned index = 0; index < m_uiHashSize; ++index)
        while (auto* item = m_ppkHashTable[index])
        {
            m_ppkHashTable[index] = item->m_pkNext;
            ClearValue(item);
            DeleteItem(item);
        }
    m_kItemCount.m_uiCount = 0;
}

namespace FnvStartup {
void ClearFormIDMap()
{
    if (TESForm::ms_pFormIDMap)
        TESForm::ms_pFormIDMap->RemoveAll();
}
}

// 0x004839c0. Read a full TESForm pointer from the native hash node.
TESForm* TESForm::GetFormByID(unsigned id)
{
    TESForm* form = nullptr;
    return ms_pFormIDMap && ms_pFormIDMap->GetAt(id, form) ? form : nullptr;
}

TESForm* TESForm_GetFormByNumericID(unsigned id) { return TESForm::GetFormByID(id); }

// 0x00485c10. Only persistent identities are recorded in the form index.
void TESForm::SetRefID(unsigned id, bool updateFile)
{
    const auto oldId = iFormID;
    if (id == oldId)
        return;
    if (!IsTemporary())
    {
        if (!ms_pFormIDMap && id)
            InitializeFormIDMap();
        if (oldId)
        {
            if (ms_pFormIDMap)
                ms_pFormIDMap->RemoveAt(oldId);
            if (updateFile && g_dataHandler)
                g_dataHandler->RemoveIDFromDataHandler(oldId);
        }
        if (id)
            ms_pFormIDMap->SetAt(id, this);
    }
    iFormID = id;
}

// 0x00460140. Several matching units mirror this node as two pointer words.
static_assert(sizeof(BSSimpleList<TESFile*>) == sizeof(TESForm::m_kSourceFiles), "TESForm source list");
BSSimpleList<TESFile*>* TESForm::GetSourceFiles()
{
    return reinterpret_cast<BSSimpleList<TESFile*>*>(&m_kSourceFiles);
}

// 0x00483370, 0x00483630. The shared form table starts with the first
// form and is released after the last form. Load-time forms receive
// their IDs later, from the plugin record rather than the runtime counter.
TESForm::TESForm() : cFormType(0), iFormFlags(8), iFormID(0), m_kSourceFiles{}
{
    if (liveForms == 0)
        InitializeFormIDMap();
    if (g_dataHandler && !g_dataHandler->bLoadingFiles)
    {
        iFormID = g_dataHandler->GetNextID();
        if (auto* file = g_dataHandler->pActiveFile)
            SetFile(file);
        if (iFormID <= 0x7ff)
            SetRefID(0x800, true);
        if (iFormID)
            ms_pFormIDMap->SetAt(iFormID, this);
    }
    ++liveForms;
}

void TESForm::UpdateFormChangeFlags()
{
    if (IsTemporary())
        return;
    if (ms_pFormIDMap)
        ms_pFormIDMap->RemoveAt(iFormID);
    for (unsigned i = 0; ms_pAllForms && i < static_cast<const NiTLargePrimitiveArray<TESForm*>*>(ms_pAllForms)->GetSize(); ++i)
    {
        if (ms_pAllForms->GetAt(i) == this)
        {
            ms_pAllForms->RemoveAt(i);
            break;
        }
    }
    if (g_dataHandler)
        g_dataHandler->RemoveIDFromDataHandler(iFormID);
}

TESForm::~TESForm()
{
    UpdateFormChangeFlags();
    GetSourceFiles()->RemoveAll();
    if (!IsTemporary())
    {
        if (g_TESSaveLoadGame)
        {
            g_TESSaveLoadGame->HasFormChanges(this, false);
            g_TESSaveLoadGame->FinalizeForm(this);
        }
        if (g_BGSSaveLoadGame)
            g_BGSSaveLoadGame->RemoveChanges(this);
    }
    if (--liveForms == 0)
        TESForm_ReleaseFormDataStructures();
}
