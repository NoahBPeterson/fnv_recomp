// The map owns a reference until the main-thread postprocess/cancel slot
// removes that specific job. The I/O queue holds a separate reference.
#include "IO_TASK_PRIORITY.h"
#include "TESObjectLAND.h"
#include "fnv_cell_water.h"

void BGSAutoWater_GeneratePlaceableWaterForCell(TESObjectCELL*);
struct CellLoadData
{
    int iX, iY;
    TESWorldSpace* worldSpace;
    TESObjectCELL* cell;
    bool loaded;
};

extern IOManager* DAT_01202d98;
ExteriorCellLoader* DAT_011c9618 = nullptr;
void ExteriorCellLoader_Initialize()
{
    if (!DAT_011c9618)
        DAT_011c9618 = new ExteriorCellLoader;
}
void ExteriorCellLoader_Release()
{
    delete DAT_011c9618;
    DAT_011c9618 = nullptr;
}

ExteriorCellLoader::ExteriorCellLoader() : requests(new FnvStartup::CellRequests) {}
ExteriorCellLoader::~ExteriorCellLoader()
{
    ClearData();
    delete requests;
}
void ExteriorCellLoader::ClearData()
{
    if (DAT_01202d98)
        requests->Clear(*DAT_01202d98);
}
void ExteriorCellLoader::ExteriorCellLoader_CancelAllCellLoads() { ClearData(); }
int ExteriorCellLoader::CallVirtual17() { return requests->Count(); }
void ExteriorCellLoader::RemoveCell(int x, int y, ExteriorCellLoaderTask* job)
{
    requests->Remove(x, y, job);
}
void ExteriorCellLoader::PostProcessCompletedTasks()
{
    if (DAT_01202d98)
        requests->PostProcess(*DAT_01202d98);
}
int ExteriorCellLoader::ExteriorCellLoader_TryCancelTasks()
{
    return DAT_01202d98 ? requests->TryCancel(*DAT_01202d98) : 0;
}
void ExteriorCellLoader::ExteriorCellLoader_WaitForTasks()
{
    if (DAT_01202d98 && requests->Count())
        DAT_01202d98->LoadQueuedPriority(IO_TASK_PRIORITY_IO_TASK_PRIORITY_CRITICAL);
}

void ExteriorCellLoader::ExteriorCellLoader_QueueCellLoad(TESWorldSpace* world, int x, int y)
{
    if (!world || !DAT_01202d98 || !g_TES || x < -32768 || x > 32767 || y < -32768 || y > 32767)
        return;
    if (auto* cell = world->GetCellAtGridPosition(x, y))
    {
        auto** buffer = g_TES->pExteriorBuffer;
        const auto capacity = g_011c3c90.GetUInt();
        for (unsigned i = 0; buffer && i < capacity; ++i)
            if (buffer[i] == cell)
            {
                g_TES->AddToBuffer(cell);
                return;
            }
    }
    if (!requests->Has(x, y))
        requests->Submit(*DAT_01202d98, x, y, new ExteriorCellLoaderTask(this, world, x, y));
}

ExteriorCellLoaderTask::ExteriorCellLoaderTask(ExteriorCellLoader* owner, TESWorldSpace* world, int x, int y)
    : IOTask(0), loader(owner), data(new CellLoadData{})
{
    data->iX = x;
    data->iY = y;
    data->worldSpace = world;
}
ExteriorCellLoaderTask::~ExteriorCellLoaderTask() { delete data; }

bool ExteriorCellLoaderTask::GetDescription(char* out, unsigned capacity)
{
    if (!out || !capacity)
        return false;
    const int n = std::snprintf(out, capacity, "ExteriorCellLoaderTask for cell ( %i, %i )", data->iX, data->iY);
    return n >= 0 && static_cast<unsigned>(n) < capacity;
}
void ExteriorCellLoaderTask::Run()
{
    // 0x00528620: use the same typed CELL throughout the worker and handoff.
    auto*& cell = data->cell;
    if (!cell)
    {
        cell = data->worldSpace->LoadExteriorCell(data->iX, data->iY);
        if (cell && !cell->GetHasTempData())
            return; // A failed read is not a request for a new, empty cell.
    }
    if (!cell && g_dataHandler)
        cell = g_dataHandler->CreateExteriorCell(nullptr, data->iX, data->iY, data->worldSpace);
    if (!cell)
        return;

    if (!cell->Load3D())
        return;
    if (auto* land = cell->GetLandscape())
    {
        if (!land->LoadVertices(true))
            return;
        land->DrawLandBorder(g_TES && GetTESRegionState(g_TES));
        if (!cell->cWaterState)
        {
            const NiPoint2 extents = land->GetMinMaxLandHeight();
            FnvStartup::CheckExteriorWater(cell->cCellFlags, cell->cWaterState,
                extents.x, cell->GetWaterHeight(), g_011c7adc.GetBoolValue(),
                [cell] { BGSAutoWater_GeneratePlaceableWaterForCell(cell); });
        }
    }
    data->loaded = true;
    cell->QueueReferences(true);
}
void ExteriorCellLoaderTask::Finish() { AddToPostProcessQueue(); }
void ExteriorCellLoaderTask::ProcessLoadedAnimIdle()
{
    if (!BSTask_int64_GetTaskCanceled() && data->loaded && data->cell && g_TES && data->cell->Get3D_00545cb0())
        g_TES->AddToBuffer(data->cell);
    data->loaded = false;
    loader->RemoveCell(data->iX, data->iY, this);
}
void ExteriorCellLoaderTask::Cancel(BS_TASK_STATE previous, void* owner)
{
    IOTask::Cancel(previous, owner);
    if (data->cell && g_TES && g_dataHandler && g_TES->IsCellBuffered(data->cell, false))
        g_dataHandler->UnloadCell(data->cell);
    loader->RemoveCell(data->iX, data->iY, this);
}
