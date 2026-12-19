// Shared PC ExtraDataList operations using the native BSExtraData chain.
// The matcher's other helper receivers still live in their original units.
#include <cstring>
#include <memory>
#include <mutex>
#include "BGSSaveLoadGame.h"
#include "ExtraCellAcousticSpace.h"
#include "ExtraCellImageSpace.h"
#include "ExtraCellWaterType.h"
#include "ExtraEncounterZone.h"
#include "ExtraGlobal.h"
#include "ExtraHavok.h"
#include "CellMopp.h"
#include "bhkWorld.h"
#include "ExtraOwnership.h"
#include "ExtraPersistentCell.h"
#include "ExtraRank.h"
#include "BSMultiBoundRoom.h"
#include "BSMultiBoundShape.h"
#include "ExtraRoom.h"
#include "ExtraRoomRefData.h"
#include "ExtraMultiBound.h"
#include "TESRegionList.h"
#include "fnv_native_tes_world_form_deps.h"

extern BGSSaveLoadGame* g_BGSSaveLoadGame;

namespace {
std::recursive_mutex& NativeExtraListLock()
{
    static std::recursive_mutex lock;
    return lock;
}

void SetPresent(BaseExtraList& list, unsigned type, bool present)
{
    if (type >= sizeof list.iFlags * 8)
        return;
    const auto bit = static_cast<unsigned char>(1u << (type % 8));
    if (present)
        list.iFlags[type / 8] |= bit;
    else
        list.iFlags[type / 8] &= static_cast<unsigned char>(~bit);
}

BSExtraData* FindExtra(const BaseExtraList& list, unsigned type)
{
    for (auto* extra = list.pHead; extra; extra = extra->pNext)
        if (extra->cEtype == type)
            return extra;
    return nullptr;
}

struct CellEditorIDExtra : BSExtraData
{
    explicit CellEditorIDExtra(const char* id) : BSExtraData(6) { text.Set(id, 0); }
    bool Compare(BSExtraData* rhs) override
    {
        const auto* other = dynamic_cast<CellEditorIDExtra*>(rhs);
        return !other || _stricmp(text.pString ? text.pString : "",
                                  other->text.pString ? other->text.pString : "") != 0;
    }
    BSStringT<char> text;
};

struct CellRegionListExtra : BSExtraData
{
    explicit CellRegionListExtra(TESRegionList* list) : BSExtraData(4), regions(list) {}
    std::unique_ptr<TESRegionList> regions;
};

struct NativeCellImpactExtra : BSExtraData
{
    NativeCellImpactExtra() : BSExtraData(0x8c) {}
    bool Compare(BSExtraData* rhs) override
    {
        const auto* other = dynamic_cast<NativeCellImpactExtra*>(rhs);
        return !other || swap.Differs(other->swap);
    }
    NativeWorldImpactSwap swap;
};

template<unsigned Type, class T>
struct CellFormExtra : BSExtraData
{
    explicit CellFormExtra(T* form) : BSExtraData(Type), value(form) {}
    bool Compare(BSExtraData* rhs) override
    {
        const auto* other = dynamic_cast<CellFormExtra*>(rhs);
        return !other || value != other->value;
    }
    T* value;
};

template<class Extra, class Value, class Assign, class Create>
void SetCellExtra(BaseExtraList& list, unsigned char type, Value* value, Assign assign, Create create)
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    if (!value)
    {
        list.RemoveExtra(type);
        return;
    }
    if (auto* current = dynamic_cast<Extra*>(FindExtra(list, type)))
        assign(*current, value);
    else
        list.AddExtra(create(value));
}

void ClearExtraChain(BaseExtraList& list, bool destroy)
{
    auto* head = list.pHead;
    list.pHead = nullptr;
    std::memset(list.iFlags, 0, sizeof list.iFlags);
    if (destroy)
        while (head)
        {
            auto* next = head->pNext;
            delete head;
            head = next;
        }
}
}

BSExtraData::BSExtraData(unsigned char type)
    : cEtype(type), unknown05(0), unknown06(0), unknown07(0), pNext(nullptr)
{}
BSExtraData::~BSExtraData() = default;
bool BSExtraData::Compare(BSExtraData* extra) { return !extra || cEtype != extra->cEtype; }

void* BaseExtraList::vf00(unsigned flags)
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    ClearExtraChain(*this, true);
    if (flags & 1)
        ::operator delete(this);
    return this;
}

ExtraDataList::~ExtraDataList() { BaseExtraList_RemoveAll(true); }
void* ExtraDataList::vf00(unsigned flags)
{
    if (flags & 1)
        delete this;
    else
        this->~ExtraDataList();
    return this;
}

BSExtraData* BaseExtraList::GetExtraData(unsigned char type) { return static_cast<const BaseExtraList&>(*this).GetExtraData(type); }
BSExtraData* BaseExtraList::GetExtraData(unsigned char type) const
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    return FindExtra(*this, type);
}
BSExtraData* ExtraDataList::GetExtraData(unsigned char type) { return BaseExtraList::GetExtraData(type); }

ExtraActorCause::~ExtraActorCause() = default;

// 00567f00 / 00567f40 and 0042e930. The extra owns a reference, so
// replacing it must retain the new cause and drop the old one exactly once.
ActorCause* TESObjectREFR::GetActorCause()
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    auto* extra = dynamic_cast<ExtraActorCause*>(FindExtra(m_Extra, 0x60));
    return extra ? extra->spActorCause.m_pObject : nullptr;
}

void TESObjectREFR::SetActorCause(ActorCause* cause)
{
    SetCellExtra<ExtraActorCause>(m_Extra, 0x60, cause,
        [](ExtraActorCause& extra, ActorCause* value) { extra.SetActorCause(value); },
        [](ActorCause* value) {
            auto* extra = new ExtraActorCause;
            extra->SetActorCause(value);
            return extra;
        });
    MarkAsModified(0x80000000u);
}

ExtraRoom::ExtraRoom() : BSExtraData(0x79) {}
ExtraRoomRefData::ExtraRoomRefData() : BSExtraData(0x7b), pData(nullptr) {}
ExtraRoomRefData::~ExtraRoomRefData() { delete pData; }

bool ExtraRoomRefData::Compare(BSExtraData* extra) // 00420530: true means different
{
    auto* other = dynamic_cast<ExtraRoomRefData*>(extra);
    if (!other || !pData || !other->pData)
        return !other || pData != other->pData;
    if (pData->bIsMaster != other->pData->bIsMaster)
        return true;
    auto* a = &pData->kLinkedRooms;
    auto* b = &other->pData->kLinkedRooms;
    while (a && b)
    {
        if (a->m_item != b->m_item)
            return true;
        a = a->m_pkNext;
        b = b->m_pkNext;
    }
    return a || b;
}

void ExtraDataList::AddRoomLinkedRoomRef(TESObjectREFR* ref) // 00420c10
{
    if (!ref)
        return;
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    auto* extra = static_cast<ExtraRoomRefData*>(FindExtra(*this, 0x7b));
    if (!extra)
    {
        extra = new ExtraRoomRefData;
        AddExtra(extra);
    }
    if (!extra->pData)
        extra->pData = new RoomRefData;
    auto& links = extra->pData->kLinkedRooms;
    if (!links.IsInList(ref))
        links.AddHead(ref);
}

void ExtraDataList::SetRoomIsMaster(bool master) // 00420870
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    auto* extra = static_cast<ExtraRoomRefData*>(FindExtra(*this, 0x7b));
    if (extra && extra->pData)
        extra->pData->bIsMaster = master;
}

void ExtraDataList::SetMultiBound(BSMultiBound* value) // 00422050
{
    SetCellExtra<ExtraMultiBound>(*this, 0x61, value,
        [](auto& extra, auto* bound) { extra.spBound = bound; },
        [](auto* bound) { auto* extra = new ExtraMultiBound; extra->spBound = bound; return extra; });
}

void ExtraDataList::SetRoomNode(BSMultiBoundRoom* value) // 00420f00
{
    SetCellExtra<ExtraRoom>(*this, 0x79, value,
        [](auto& extra, auto* room) { extra.spRoom = room; },
        [](auto* room) { auto* extra = new ExtraRoom; extra->spRoom = room; return extra; });
}
bool BaseExtraList::HasExtraData(unsigned char type) { return GetExtraData(type) != nullptr; }

BSExtraData* BaseExtraList::AddExtra(BSExtraData* extra)
{
    if (!extra)
        return nullptr;
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    auto** link = &pHead;
    if (!BaseExtraList_IsHighUseExtra(extra->cEtype))
        while (*link)
            link = &(*link)->pNext;
    extra->pNext = *link;
    *link = extra;
    SetPresent(*this, extra->cEtype, true);
    return extra;
}

void BaseExtraList::RemoveExtra(unsigned char type)
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    auto** link = &pHead;
    while (auto* extra = *link)
    {
        if (extra->cEtype == type)
        {
            *link = extra->pNext;
            SetPresent(*this, type, FindExtra(*this, type) != nullptr);
            delete extra;
            break;
        }
        link = &extra->pNext;
    }
}
void BaseExtraList::RemoveExtra(unsigned type)
{
    if (type <= 0xff)
        RemoveExtra(static_cast<unsigned char>(type));
}

void ExtraDataList::BaseExtraList_RemoveAll(bool destroy)
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    ClearExtraChain(*this, destroy);
}

void ExtraDataList::RemoveNonPersistentCellData()
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    const bool reconstructing = g_BGSSaveLoadGame && g_BGSSaveLoadGame->GetReconstructingForms();
    auto** link = &pHead;
    std::memset(iFlags, 0, sizeof iFlags);
    while (auto* extra = *link)
    {
        const auto type = extra->cEtype;
        if (type == 4 || (reconstructing && (type == 1 || type == 2)))
        {
            SetPresent(*this, type, true);
            link = &extra->pNext;
        }
        else
        {
            *link = extra->pNext;
            delete extra;
        }
    }
}

void ExtraDataList::SetCellEditorID(const char* id)
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    if (!id || !*id)
        RemoveExtra(static_cast<unsigned char>(6));
    else if (auto* current = dynamic_cast<CellEditorIDExtra*>(FindExtra(*this, 6)))
        current->text.Set(id, 0);
    else
        AddExtra(new CellEditorIDExtra(id));
}
char* ExtraDataList::GetCellEditorID() const
{
    const auto* extra = dynamic_cast<CellEditorIDExtra*>(BaseExtraList::GetExtraData(6));
    return extra ? extra->text.pString : nullptr;
}
TESRegionList* ExtraDataList::GetCellRegions() const
{
    const auto* extra = dynamic_cast<CellRegionListExtra*>(BaseExtraList::GetExtraData(4));
    return extra ? extra->regions.get() : nullptr;
}
void ExtraDataList::SetCellRegions(TESRegionList* regions)
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    if (!regions)
        RemoveExtra(static_cast<unsigned char>(4));
    else if (auto* current = dynamic_cast<CellRegionListExtra*>(FindExtra(*this, 4)))
    {
        if (current->regions.get() != regions)
            current->regions.reset(regions);
    }
    else
        AddExtra(new CellRegionListExtra(regions));
}
NativeWorldImpactSwap* ExtraDataList::GetCellImpactSwap() const
{
    auto* extra = dynamic_cast<NativeCellImpactExtra*>(BaseExtraList::GetExtraData(0x8c));
    return extra ? &extra->swap : nullptr;
}
NativeWorldImpactSwap& ExtraDataList::CreateCellImpactSwap()
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    if (auto* existing = GetCellImpactSwap())
        return *existing;
    auto* extra = new NativeCellImpactExtra;
    AddExtra(extra);
    return extra->swap;
}

// 0040eda0 / 0040ee70: release the collision mesh before the world.
ExtraHavok::ExtraHavok(bhkWorld* world) : BSExtraData(1), References(world) {}
ExtraHavok::~ExtraHavok() = default;

// 0041b8d0/0041b9a0 and 0041ba60/0041bb10 share one type-1 entry.
bhkWorld* ExtraDataList::GetHavokWorld() const
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    auto* extra = dynamic_cast<ExtraHavok*>(FindExtra(*this, 1));
    return extra ? extra->m_pHavokWorld.m_pObject : nullptr;
}

void ExtraDataList::SetHavokWorld(bhkWorld* world)
{
    SetCellExtra<ExtraHavok>(*this, 1, world,
        [](ExtraHavok& extra, bhkWorld* value) { extra.m_pHavokWorld = value; },
        [](bhkWorld* value) { return new ExtraHavok(value); });
}

CellMopp* ExtraDataList::GetCellMopp() const
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    auto* extra = dynamic_cast<ExtraHavok*>(FindExtra(*this, 1));
    return extra ? extra->spCellMopp.m_pObject : nullptr;
}

void ExtraDataList::SetCellMopp(CellMopp* mesh)
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    FnvCellPhysics::SetMesh(dynamic_cast<ExtraHavok*>(FindExtra(*this, 1)), mesh,
        [this](ExtraHavok* extra) { AddExtra(extra); });
}

void ExtraDataList::SetOwnership(TESForm* owner)
{
    SetCellExtra<ExtraOwnership>(*this, 0x21, owner,
        [](ExtraOwnership& extra, TESForm* value) { extra.pOwner = value; },
        [](TESForm* value) { return new ExtraOwnership(value); });
}
void ExtraDataList::SetPersistentCell(TESObjectCELL* cell) // 0x0041d390
{
    SetCellExtra<ExtraPersistentCell>(*this, 0xc, cell,
        [](ExtraPersistentCell& extra, TESObjectCELL* value) { extra.cell = value; },
        [](TESObjectCELL* value) { return new ExtraPersistentCell(value); });
}
TESObjectCELL* ExtraDataList::GetPersistentCell() const // 0x0041d460
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    const auto* extra = dynamic_cast<ExtraPersistentCell*>(FindExtra(*this, 0xc));
    return extra ? extra->cell : nullptr;
}
void ExtraDataList::SetGlobal(TESGlobal* global)
{
    SetCellExtra<ExtraGlobal>(*this, 0x22, global,
        [](ExtraGlobal& extra, TESGlobal* value) { extra.pGlobalForm = value; },
        [](TESGlobal* value) { return new ExtraGlobal(value); });
}
void ExtraDataList::SetRank(int rank)
{
    const std::lock_guard<std::recursive_mutex> guard(NativeExtraListLock());
    if (rank == -1)
        RemoveExtra(static_cast<unsigned char>(0x23));
    else if (auto* extra = dynamic_cast<ExtraRank*>(FindExtra(*this, 0x23)))
        extra->m_iRank = rank;
    else
        AddExtra(new ExtraRank(rank));
}
void ExtraDataList::SetMusicType(BGSMusicType* music)
{
    using Extra = CellFormExtra<7, BGSMusicType>;
    SetCellExtra<Extra>(*this, 7, music,
        [](Extra& extra, BGSMusicType* value) { extra.value = value; },
        [](BGSMusicType* value) { return new Extra(value); });
}
void ExtraDataList::SetClimate(TESClimate* climate)
{
    using Extra = CellFormExtra<8, TESClimate>;
    SetCellExtra<Extra>(*this, 8, climate,
        [](Extra& extra, TESClimate* value) { extra.value = value; },
        [](TESClimate* value) { return new Extra(value); });
}
void ExtraDataList::SetAcousticSpace(BGSAcousticSpace* space)
{
    SetCellExtra<ExtraCellAcousticSpace>(*this, 0x81, space,
        [](ExtraCellAcousticSpace& extra, BGSAcousticSpace* value) { extra.pSpace = value; },
        [](BGSAcousticSpace* value) { return new ExtraCellAcousticSpace(value); });
}
void ExtraDataList::SetImageSpace(TESImageSpace* space)
{
    SetCellExtra<ExtraCellImageSpace>(*this, 0x59, space,
        [](ExtraCellImageSpace& extra, TESImageSpace* value) { extra.pImageSpace = value; },
        [](TESImageSpace* value) { return new ExtraCellImageSpace(value); });
}
void ExtraDataList::SetWaterType(TESWaterForm* water)
{
    SetCellExtra<ExtraCellWaterType>(*this, 3, water,
        [](ExtraCellWaterType& extra, TESWaterForm* value) { extra.pWater = value; },
        [](TESWaterForm* value) { auto* extra = new ExtraCellWaterType; extra->pWater = value; return extra; });
}
void ExtraDataList::SetEncounterZone(BGSEncounterZone* zone)
{
    SetCellExtra<ExtraEncounterZone>(*this, 0x74, zone,
        [](ExtraEncounterZone& extra, BGSEncounterZone* value) { extra.pZone = value; },
        [](BGSEncounterZone* value) { auto* extra = new ExtraEncounterZone; extra->pZone = value; return extra; });
}
