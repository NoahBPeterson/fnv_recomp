// Keep TESFile* as the key and the offsets themselves as disk-sized words.
#include <cstdint>
#include <cmath>
#include <cstring>
#include <limits>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "BGSImpactData.h"
#include "BGSEncounterZone.h"
#include "BGSMusicType.h"
#include "BGSTerrainManager.h"
#include "NiRefObject.h"
#include "fnv_cell_scene.h"
#include "TESImageSpace.h"
#include "TESBoundObject.h"
#include "TESWaterForm.h"

bool NativeWorldImpactSwap::Load(TESFile& file)
{
    if (file.GetChunkID() == 0x46504d49) // IMPF
        return file.GetChunkSize() == footstepNames.size() &&
            file.GetChunkData(footstepNames.data(), 0);

    unsigned data[3]{};
    if (file.GetChunkSize() != sizeof data || !file.GetChunkData(data, sizeof data))
        return false;
    if (file.IsEndianConversionRequired())
        for (auto& value : data)
            value = _byteswap_ulong(value);
    if (data[0] >= entries.size())
        return false;
    if (data[1] != data[2])
    {
        auto& set = entries[data[0]];
        for (auto& entry : set)
            if (entry.sourceId == data[1])
            {
                entry.replacementId = data[2];
                return true;
            }
        set.push_back({data[1], data[2]});
    }
    return true;
}

namespace {
constexpr float kLargestCoordinate = (std::numeric_limits<float>::max)();

TESFile* SourceFile(TESFile* file)
{
    while (file && file->GetThreadSafeRootFile())
        file = file->GetThreadSafeRootFile();
    return file;
}

struct CellGridBounds
{
    int minX, minY, maxX, maxY;

    bool Read(const TESWorldSpace::CellOffsetData& data)
    {
        // The default FLT_MAX values mean bounds have not been loaded.
        return Convert(data.minimum.x, minX) && Convert(data.minimum.y, minY) &&
            Convert(data.maximum.x, maxX) && Convert(data.maximum.y, maxY) &&
            minX <= maxX && minY <= maxY;
    }

    static bool Convert(float value, int& cell)
    {
        if (!(value >= -2147483648.0f && value < 2147483648.0f))
            return false;
        cell = static_cast<int>(value) >> 12;
        return true;
    }

    std::uint64_t Width() const { return std::uint64_t(maxX - minX) + 1; }
    std::uint64_t Height() const { return std::uint64_t(maxY - minY) + 1; }
};
}

struct TESWorldSpace::CellOffsetMap::Entry
{
    TESFile* file;
    Entry* next;
    CellOffsetData data;
};

TESWorldSpace::CellOffsetData::CellOffsetData()
    : minimum{kLargestCoordinate, kLargestCoordinate}, maximum{-kLargestCoordinate, -kLargestCoordinate}
{}

TESWorldSpace::CellOffsetData::~CellOffsetData() { delete[] offsets; }
TESWorldSpace::CellOffsetMap::CellOffsetMap() : head(nullptr) {}
TESWorldSpace::CellOffsetMap::~CellOffsetMap() { Clear(); }
TESWorldSpace::CellOffsetData* TESWorldSpace::CellOffsetMap::Find(TESFile* file)
{
    for (auto* entry = head; entry; entry = entry->next)
        if (entry->file == file)
            return &entry->data;
    return nullptr;
}

TESWorldSpace::CellOffsetData* TESWorldSpace::CellOffsetMap::GetOrCreate(TESFile* file)
{
    if (auto* data = Find(file))
        return data;
    head = new Entry{file, head, {}};
    return &head->data;
}

void TESWorldSpace::CellOffsetMap::Clear()
{
    while (head)
    {
        auto* entry = head;
        head = head->next;
        delete entry;
    }
}

TESWorldSpace::CellOffsetData* TESWorldSpace::CreateOffsetData(TESFile* file)
{
    return OffsetDataMap.GetOrCreate(SourceFile(file));
}

TESWorldSpace::CellOffsetData* TESWorldSpace::GetOffsetData(TESFile* file)
{
    return OffsetDataMap.Find(SourceFile(file));
}

int TESWorldSpace::GetIndexForCellCoord(TESFile* file, int x, int y)
{
    const auto* data = GetOffsetData(file);
    CellGridBounds grid{};
    if (!data || !grid.Read(*data) || x < grid.minX || x > grid.maxX || y < grid.minY || y > grid.maxY)
        return -1;
    const auto index = grid.Width() * (y - grid.minY) + (x - grid.minX);
    return index < data->count ? static_cast<int>(index) : -1;
}

void TESWorldSpace::AdjustCellOffsets(TESFile* file, unsigned delta)
{
    const auto* data = GetOffsetData(file);
    CellGridBounds grid{};
    if (!delta || !data || !data->offsets || !grid.Read(*data))
        return;
    const auto cells = grid.Width() * grid.Height();
    const auto count = cells < data->count ? static_cast<unsigned>(cells) : data->count;
    for (unsigned i = 0; i < count; ++i)
        if (data->offsets[i])
            data->offsets[i] += delta;
}

void TESWorldSpace::FreeOffsetData() { OffsetDataMap.Clear(); }

char* TESWorldSpace::GetName() const
{
    return cEditorID.text ? cEditorID.text : const_cast<char*>("");
}

bool TESWorldSpace::SetEditorID_AtRuntime(const char* id) { return SetDateTimeText(id); }
bool TESWorldSpace::Unk_09(void* file) { return LoadPartial(static_cast<TESFile*>(file)); }
bool TESWorldSpace::Unk_1F(void* file) { return FindInFileFast(static_cast<TESFile*>(file)); }

void SwapWorldRecordWords(void* buffer, unsigned count)
{
    auto* bytes = static_cast<unsigned char*>(buffer);
    for (unsigned i = 0; i < count; ++i, bytes += 4)
    {
        const auto a = bytes[0], b = bytes[1];
        bytes[0] = bytes[3];
        bytes[1] = bytes[2];
        bytes[2] = b;
        bytes[3] = a;
    }
}

void SwapWorldMapRecord(void* buffer)
{
    // MNAM: two 32-bit dimensions and four 16-bit cell coordinates.
    SwapWorldRecordWords(buffer, 2);
    auto* bytes = static_cast<unsigned char*>(buffer) + 8;
    for (unsigned i = 0; i < 4; ++i, bytes += 2)
    {
        const auto low = bytes[0];
        bytes[0] = bytes[1];
        bytes[1] = low;
    }
}

void LoadWorldTextureChunk(TESTexture* texture, TESFile* file)
{
    const auto length = file->GetChunkSize();
    if (!length)
    {
        texture->FullNameComponent.Set(nullptr, 0);
        return;
    }
    std::vector<char> text(size_t(length) + 1, 0);
    if (file->GetChunkData(text.data(), 0))
        texture->FullNameComponent.Set(text.data() + (text[0] == '\\' ? 1 : 0), 0);
}

void TESFullName::LoadFullNameChunk(TESFullName* name, TESFile* file)
{
    if (!name || !file || file->GetChunkID() != 0x4c4c5546) // FULL
        return;
    const auto length = file->GetChunkSize();
    if (!length)
    {
        name->SetFullName(static_cast<const char*>(nullptr));
        return;
    }
    std::vector<char> text(size_t(length) + 1, 0);
    if (file->GetChunkData(text.data(), 0))
        name->SetFullName(static_cast<const char*>(text.data()));
}

void TESWorldSpace::ClearWorldSpaceReferences()
{
    auto& pending = RecordState();
    pending.climate = pending.water = pending.lodWater = 0;
    pClimate = nullptr;
    pWorldWater = pLODWater = nullptr;
    fLODWaterHeight = fDefaultWaterHeight = 0.0f;
    fDefaultLandHeight = -2048.0f;
    TESTexture::FullNameComponent.Set(nullptr, 0);
    std::memset(WorldMapData, 0, 16);
}

void TESWorldSpace::InitializeData_00583070()
{
    RecordState() = {};
    pParentWorld = nullptr;
    pImageSpace = nullptr;
    pEncounterZone = nullptr;
    cFlags = 0;
    sParentUseFlags = 0;
    if (!TESForm::IsReservedFormID(GetFormID()))
        SetFlagBit0(true);
    ClearWorldSpaceReferences();
    const float scale = 1.0f;
    std::memcpy(WorldMapData + 16, &scale, sizeof scale);
    std::memset(WorldMapData + 20, 0, 8);
    CanopyShadowTexture.Init();
    WaterNoiseTexture.Init();
}

void TESWorldSpace::InitializeComponent() { InitializeData_00583070(); }

void TESWorldSpace::ClearData_00583180()
{
    FnvCellScene::ReleaseGraph(spPortalGraph.node);
    delete pImpactSwap;
    pImpactSwap = nullptr;
}

void TESWorldSpace::ClearData() { ClearData_00583180(); }

namespace {
template<class Form>
Form* ResolveWorldForm(unsigned id, TESFile* source, TESForm& owner, const char* type)
{
    if (!id)
        return nullptr;
    TESForm::RemapFormIDForFile(id, source);
    auto* form = dynamic_cast<Form*>(TESForm::GetFormByID(id));
    if (!form)
        Warning("MASTERFILE: Unable to find %s (%08X) on %s (%08X).",
                type, id, static_cast<const TESForm&>(owner).GetName(), owner.GetFormID());
    return form;
}
}

void NativeWorldImpactSwap::Resolve(TESForm& owner)
{
    auto* file = owner.GetFile(-1);
    for (auto& set : entries)
        for (auto& entry : set)
        {
            entry.source = ResolveWorldForm<BGSImpactData>(entry.sourceId, file, owner, "source impact");
            entry.replacement = ResolveWorldForm<BGSImpactData>(entry.replacementId, file, owner, "replacement impact");
        }
}

bool NativeWorldImpactSwap::Differs(const NativeWorldImpactSwap& other) const
{
    if (footstepNames != other.footstepNames)
        return true;
    for (unsigned material = 0; material < entries.size(); ++material)
    {
        const auto& a = entries[material];
        const auto& b = other.entries[material];
        if (a.size() != b.size())
            return true;
        for (const auto& entry : a)
        {
            bool found = false;
            for (const auto& candidate : b)
                if (entry.sourceId == candidate.sourceId && entry.replacementId == candidate.replacementId)
                {
                    found = true;
                    break;
                }
            if (!found)
                return true;
        }
    }
    return false;
}

void NativeWorldImpactSwap::Save()
{
    for (unsigned material = 0; material < entries.size(); ++material)
        for (const auto& entry : entries[material])
        {
            if (!entry.source && !entry.replacement)
                continue;
            unsigned chunk[] = {material, entry.source ? entry.source->GetFormID() : 0u,
                                entry.replacement ? entry.replacement->GetFormID() : 0u};
            if (TESForm_QEndianSwapOnSave())
                for (auto& value : chunk)
                    value = _byteswap_ulong(value);
            AppendChunk(0x53504d49, chunk, sizeof chunk);
        }
    TESForm_AddChunkArray(0x46504d49, footstepNames.data(), unsigned(footstepNames.size()));
}

void TESWorldSpace::ResolveLoadedFormReferences()
{
    if (iFormFlags & 8)
        return;
    auto* file = GetFile(-1);
    auto& pending = RecordState();
    pClimate = ResolveWorldForm<TESClimate>(pending.climate, file, *this, "climate");
    pImageSpace = ResolveWorldForm<TESImageSpace>(pending.imageSpace, file, *this, "image space");
    pEncounterZone = ResolveWorldForm<BGSEncounterZone>(pending.encounterZone, file, *this, "encounter zone");
    pWorldWater = ResolveWorldForm<TESWaterForm>(pending.water, file, *this, "water");
    pLODWater = ResolveWorldForm<TESWaterForm>(pending.lodWater, file, *this, "LOD water");
    pending.musicType = ResolveWorldForm<BGSMusicType>(pending.music, file, *this, "music");
    if (pending.parent)
        SetParent(ResolveWorldForm<TESWorldSpace>(pending.parent, file, *this, "parent world"));
    if (pImpactSwap)
        pImpactSwap->Resolve(*this);
    SetInitializationState(true);
}

void TESWorldSpace::InitItem()
{
    ResolveLoadedFormReferences();
    auto* position = cellMap->GetFirstPos();
    while (position)
    {
        unsigned key;
        TESObjectCELL* cell = nullptr;
        cellMap->GetNext(position, key, cell);
        if (cell)
            cell->InitItem();
    }
    if (pPersistentCell)
        pPersistentCell->InitItem();
    terrain = new BGSTerrainManager(this);
}

TESObjectCELL* TESWorldSpace::GetInteriorCell() { return pPersistentCell; }
void* TESWorldSpace::GetFieldD0() { return pEncounterZone; }
int __cdecl TESWorldSpace::BuildCellKey(short x, short y)
{
    return static_cast<int>((unsigned(static_cast<unsigned short>(x)) << 16) | static_cast<unsigned short>(y));
}

bool TESWorldSpace::AddCell(TESObjectCELL* cell)
{
    if (!cell || cell->IsCellInterior())
        return false;
    if (cell->IsCellPersistent())
    {
        if (pPersistentCell)
            return false;
        pPersistentCell = cell;
    }
    else
    {
        const auto x = cell->GetCellGridX();
        const auto y = cell->GetCellGridY();
        const auto key = BuildCellKey(static_cast<short>(x), static_cast<short>(y));
        if (const auto* previous = GetCellFromKey(key))
        {
            Warning("CELLS: Cell (%08X) %s already exists at coord (%i, %i).",
                    previous->GetFormID(), previous->GetName(), x, y);
            return false;
        }
        cellMap->SetAt(key, cell);
    }
    cell->SetWorldSpace(this);
    return true;
}

bool TESWorldSpace::HasCell(TESObjectCELL* cell) { return AddCell(cell); } // Folded address 0x00587670.

void TESWorldSpace::RemoveCellFromMap(TESObjectCELL* cell)
{
    if (!cell || cell->IsCellInterior())
        return;
    if (pPersistentCell == cell)
    {
        pPersistentCell = nullptr;
        cell->SetWorldSpace(nullptr);
        return;
    }
    if (!cellMap)
        return;
    const auto key = BuildCellKey(static_cast<short>(cell->GetCellGridX()), static_cast<short>(cell->GetCellGridY()));
    if (GetCellFromKey(key) == cell)
    {
        cellMap->RemoveAt(key);
        cell->SetWorldSpace(nullptr);
    }
}

void TESWorldSpace::ClearCellMap()
{
    if (!IsTemporary())
    {
        auto* position = cellMap->GetFirstPos();
        while (position)
        {
            unsigned key;
            TESObjectCELL* cell = nullptr;
            cellMap->GetNext(position, key, cell);
            // Bulk deletion owns the entries until RemoveAll. Don't let
            // individual cell destructors edit the map during this walk.
            if (cell && cell->GetParentWorldSpace() == this)
                cell->SetWorldSpace(nullptr);
            delete cell;
        }
    }
    cellMap->RemoveAll();
}

class NativeWorldReferenceIndex
{
public:
    TESWorldSpace::RecordReferences record{};
    std::mutex lock;
    std::unordered_map<unsigned, std::vector<TESObjectREFR*>> byCell;
    std::unordered_map<TESObjectREFR*, unsigned> fixedKeys;
    std::vector<TESObjectREFR*> mobile;
};

namespace {
// 0x00587c80. Only these base form types are indexed by position.
bool IsFixedWorldReference(const TESObjectREFR& ref)
{
    auto* base = ref.GetObjectReference();
    if (!base)
        return false;
    switch (base->GetFormType())
    {
    case 0x0d: case 0x15: case 0x1b: case 0x1c: case 0x20: case 0x21:
    case 0x25: case 0x26: case 0x27: case 0x2c: case 0x2d:
        return true;
    default:
        return false;
    }
}

void RemoveFromWorldReferenceList(std::vector<TESObjectREFR*>& list, TESObjectREFR* ref)
{
    list.erase(std::remove(list.begin(), list.end(), ref), list.end());
}
}

int TESWorldSpace::GetKeyForWorldCoord(const NiPoint3& point)
{
    int x, y;
    if (!CellGridBounds::Convert(point.x, x) || !CellGridBounds::Convert(point.y, y) || !std::isfinite(point.z))
        return 0x7fff7fff;
    return BuildCellKey(static_cast<short>(x), static_cast<short>(y));
}

TESObjectCELL* TESWorldSpace::GetCellByWorldPosition(const NiPoint3& point)
{
    int x, y;
    if (!CellGridBounds::Convert(point.x, x) || !CellGridBounds::Convert(point.y, y))
        return nullptr;
    return GetCellAtGridPosition(x, y);
}
TESObjectCELL* TESWorldSpace::GetCellFromWorldCoord(const NiPoint3& point) { return GetCellByWorldPosition(point); }

TESObjectCELL* TESWorldSpace::GetOrCreateCell()
{
    if (!pPersistentCell)
    {
        auto cell = std::make_unique<TESObjectCELL>();
        cell->iFormFlags |= 0x400;
        cell->CreateCellData();
        cell->SetWorldSpace(this);
        pPersistentCell = cell.release();
    }
    return pPersistentCell;
}
TESObjectCELL* TESWorldSpace::CreatePersistentCell() { return GetOrCreateCell(); }

void TESWorldSpace::AddToPersistentRefData(TESObjectREFR* ref) // 0x00587d10
{
    if (!ref || ref->IsTemporary())
        return;
    const auto* position = static_cast<const TESObjectREFR&>(*ref).GetPos();
    auto& index = *persistentRefs;
    const std::lock_guard<std::mutex> guard(index.lock);
    if (index.fixedKeys.count(ref) || std::find(index.mobile.begin(), index.mobile.end(), ref) != index.mobile.end())
        return;
    if (position && IsFixedWorldReference(*ref))
    {
        const auto key = static_cast<unsigned>(GetKeyForWorldCoord(*position));
        index.byCell[key].push_back(ref);
        index.fixedKeys.emplace(ref, key);
    }
    else
        index.mobile.push_back(ref);
}

void TESWorldSpace::RemoveFromPersistentRefData(TESObjectREFR* ref) // 0x00587e40
{
    if (!ref || !persistentRefs)
        return;
    auto& index = *persistentRefs;
    const std::lock_guard<std::mutex> guard(index.lock);
    const auto entry = index.fixedKeys.find(ref);
    if (entry == index.fixedKeys.end())
        RemoveFromWorldReferenceList(index.mobile, ref);
    else
    {
        auto bucket = index.byCell.find(entry->second);
        if (bucket != index.byCell.end())
        {
            RemoveFromWorldReferenceList(bucket->second, ref);
            if (bucket->second.empty())
                index.byCell.erase(bucket);
        }
        index.fixedKeys.erase(entry);
    }
}

void TESWorldSpace::ClearPersistentRefData() // 0x00587f40
{
    if (!persistentRefs)
        return;
    const std::lock_guard<std::mutex> guard(persistentRefs->lock);
    persistentRefs->fixedKeys.clear();
    persistentRefs->byCell.clear();
    persistentRefs->mobile.clear();
}

TESWorldSpace::RecordReferences& TESWorldSpace::RecordState()
{
    return persistentRefs->record;
}

void TESWorldSpace::InitializePersistentRefData() { persistentRefs = new NativeWorldReferenceIndex; }

void TESWorldSpace::DestroyPersistentRefData()
{
    delete persistentRefs;
    persistentRefs = nullptr;
}

void TESWorldSpace::AddCellReferences(TESObjectCELL* cell) // 0x00588150
{
    if (!cell || !persistentRefs)
        return;
    const auto key = static_cast<unsigned>(BuildCellKey(static_cast<short>(cell->GetCellGridX()),
                                                        static_cast<short>(cell->GetCellGridY())));
    std::vector<TESObjectREFR*> fixed, mobile;
    {
        const std::lock_guard<std::mutex> guard(persistentRefs->lock);
        const auto bucket = persistentRefs->byCell.find(key);
        if (bucket != persistentRefs->byCell.end())
            fixed = bucket->second;
        mobile = persistentRefs->mobile;
    }
    // Reference hooks can go back through the world. Never hold the map
    // lock while invoking them. Walk the original AddHead order.
    for (auto entry = fixed.rbegin(); entry != fixed.rend(); ++entry)
        cell->AddReference(*entry, false);
    for (auto entry = mobile.rbegin(); entry != mobile.rend(); ++entry)
    {
        auto* ref = *entry;
        if (ref->GetParentCell() != cell)
            if (const auto* point = static_cast<const TESObjectREFR&>(*ref).GetPos())
                if (cell->IsPointInCell(*point))
                    cell->AddReference(ref, false);
    }
}
