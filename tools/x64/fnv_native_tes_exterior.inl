// 005854f0 and 00585b30: World -> file -> cell -> deferred records.
#include "fnv_cell_groups.h"
#include "fnv_native_tes_cell_record.h"
#include "AutoMemContext.h"
#include "TESSaveLoadGame.h"
#include "BSFile.h"

extern TESSaveLoadGame* g_TESSaveLoadGame;
extern TESWorldSpace* DAT_011c3f34;
bool __cdecl TESObjectCELL_FindLandDataInFile(TESFile*);

namespace {
bool CheckExteriorPosition(TESFile& file, unsigned offset, int x, int y)
{
    if (!file.SetOffset(offset) || file.m_currentform.form != FnvTES::CellGroups::Cell ||
        (file.GetFlags() & 0x1400u))
        return false;
    for (unsigned tag = file.GetChunkID(); tag; tag = file.GetChunkID())
    {
        if (tag == FnvTES::Tag('X','C','L','C'))
        {
            unsigned char data[FnvTES::CellRecord::ExteriorBytes];
            unsigned flags;
            int px, py;
            const unsigned size = file.GetChunkSize();
            return size <= sizeof data && file.GetChunkData(data, 0) &&
                FnvTES::CellRecord::DecodeExterior(data, size, file.bMustEndianConvert, px, py, flags) &&
                px == x && py == y;
        }
        if (!file.NextChunk())
            break;
    }
    return false;
}
}

bool TESWorldSpace::SeekToCellInWorld(TESFile* file, int x, int y)
{
    if (!file || !file->m_pFile)
        return false;
    const std::lock_guard<std::recursive_mutex> lock(FnvTES::CellReadLock());
    if (file->IsMasterFile())
    {
        auto* data = GetOffsetData(file);
        if (data && data->offsets)
        {
            const int index = GetIndexForCellCoord(file, x, y);
            if (index < 0 || static_cast<unsigned>(index) >= data->count || !data->offsets[index])
                return false;
            const auto offset = std::uint64_t(data->offset) + data->offsets[index];
            if (offset < file->m_filesize && CheckExteriorPosition(*file, static_cast<unsigned>(offset), x, y))
                return file->SetOffset(static_cast<unsigned>(offset));
        }
    }
    if (!file->FindForm(this))
        return false;
    unsigned offset = 0;
    return FnvTES::CellGroups::FindExterior(*file->m_pFile, file->bMustEndianConvert, file->m_filesize,
        file->GetOffset(), GetFormID(), x, y,
        [file](unsigned id) { TESForm::RemapFormIDForFile(id, file); return id; },
        [file, x, y](const FnvTES::CellGroups::Record& r) {
            return CheckExteriorPosition(*file, r.offset, x, y);
        }, offset) && file->SetOffset(offset);
}

TESObjectCELL* TESWorldSpace::LoadExteriorCell(int x, int y)
{
    AutoMemContext context(static_cast<MEM_CONTEXT>(26), true, __FILE__, __LINE__);
    const std::lock_guard<std::recursive_mutex> lock(FnvTES::CellReadLock());
    auto* cell = GetCellAtGridPosition(x, y);
    if (cell && cell->GetHasTempData())
        return cell;
    struct RestoreWorld
    {
        TESWorldSpace* previous;
        ~RestoreWorld() { DAT_011c3f34 = previous; }
    } restore{DAT_011c3f34};
    DAT_011c3f34 = this;
    bool valid = true;
    for (auto* node = GetSourceFiles(); node && node->m_item; node = node->m_pkNext)
    {
        auto* file = node->m_item->GetParentTESFile();
        if (!SeekToCellInWorld(file, x, y))
            continue;
        if (!cell)
        {
            auto pending = std::make_unique<TESObjectCELL>();
            pending->TESObjectCELL_SetInterior(false);
            pending->CreateCellData();
            pending->exteriorData->x = x;
            pending->exteriorData->y = y;
            if (!AddCell(pending.get()))
                return nullptr;
            cell = pending.release();
            if (g_TESSaveLoadGame)
                if (const auto id = g_TESSaveLoadGame->GetCreatedExteriorCellFormID(GetFormID(), x, y))
                    cell->SetRefID(id, true);
        }
        else if (file->GetFlags() & 0x4000u)
        {
            if (!cell->LoadTempDataFromFile(file))
                valid = false;
            continue;
        }
        if (!TESDataHandler::LoadForm(cell, file) || !cell->LoadTempDataFromFile(file))
            valid = false;
    }
    if (cell && valid)
    {
        cell->TESObjectCELL_SetHasTempData(true);
        cell->InitItem();
        AddCellReferences(cell);
    }
    if (!valid)
        Warning("CELLS: Failed to load exterior cell (%d, %d) in world %08X.", x, y, GetFormID());
    return cell;
}

// 00585ee0 searches the last source first, and follows inherited landscape.
bool TESWorldSpace::FindLandDataInFile(int x, int y, TESFile** out, unsigned* offset)
{
    if (!out || !offset)
        return false;
    *out = nullptr;
    *offset = 0;
    const std::lock_guard<std::recursive_mutex> lock(FnvTES::CellReadLock());
    std::vector<TESWorldSpace*> seen;
    auto* world = this;
    while (auto* parent = world->GetParentWorld(PU_LAND))
    {
        if (std::find(seen.begin(), seen.end(), parent) != seen.end())
            return false;
        seen.push_back(world);
        world = parent;
    }
    std::vector<TESFile*> sources;
    for (auto* node = world->GetSourceFiles(); node && node->m_item; node = node->m_pkNext)
        sources.push_back(node->m_item);
    for (auto entry = sources.rbegin(); entry != sources.rend(); ++entry)
    {
        auto* file = (*entry)->GetParentTESFile();
        if (world->SeekToCellInWorld(file, x, y) && TESObjectCELL_FindLandDataInFile(file))
        {
            *out = file;
            *offset = file->GetOffset();
            return true;
        }
    }
    return false;
}
