// PC 00453490, 00454bd0 and 00454e20 test buffer membership, not cell state.
#include "fnv_cell_buffers.h"
extern Setting g_011c3e38, g_011c3c90;
extern TESDataHandler* g_dataHandler;
bool TES::ContainsCell(TESObjectCELL* cell) { return IsInteriorBuffered(cell); }
bool TES::IsInteriorBuffered(TESObjectCELL* cell)
{
    return FnvStartup::ContainsCell(pInteriorBuffer, g_011c3e38.GetUInt(), cell);
}
bool TES::IsExteriorBuffered(TESObjectCELL* cell)
{
    return FnvStartup::ContainsCell(pExteriorBuffer, g_011c3c90.GetUInt(), cell);
}
bool TES::IsBuffered(TESObjectCELL* cell)
{
    return cell && (cell->IsInterior() ? IsInteriorBuffered(cell) : IsExteriorBuffered(cell));
}

bool TES::IsCellBuffering()
{
    if (!pWorldSpace || !pGridCellA)
        return false;
    if (iCurrentGridX < -32768 || iCurrentGridX > 32767 || iCurrentGridY < -32768 || iCurrentGridY > 32767)
        return false;
    const auto side = pGridCellA->cells.Side();
    const int half = static_cast<int>(side / 2);
    for (unsigned x = 0; x < side; ++x)
        for (unsigned y = 0; y < side; ++y)
        {
            auto* cell = pGridCellA->cells.Get(x, y)->pCell;
            if (!cell)
                cell = pWorldSpace->GetCellAtGridPosition(iCurrentGridX + static_cast<int>(x) - half,
                                                          iCurrentGridY + static_cast<int>(y) - half);
            if (!IsExteriorBuffered(cell))
                return false;
        }
    return true;
}

// 00454c20 evicts before shifting. 00454e70 evicts after shifting.
void TES::AddCellToInteriorBuffer(TESObjectCELL* cell)
{
    FnvStartup::PromoteInterior(pInteriorBuffer, g_011c3e38.GetUInt(), cell,
        [](TESObjectCELL* old) { g_dataHandler->UnloadCell(old); });
}

void TES::UpdateExteriorCellBuffer()
{
    if (!pGridCellA || iCurrentGridX == iCurrentQueuedX)
        return; // 00454fde compares queued Y with itself in the PC binary.
    FnvStartup::SortQueuedCells(pExteriorBuffer, g_011c3c90.GetUInt(),
        pGridCellA->cells.Side(), iCurrentQueuedX, iCurrentQueuedY);
}

void TES::AddCellToExteriorBuffer(TESObjectCELL* cell)
{
    if (!cell || !pGridCellA)
        return;
    UpdateExteriorCellBuffer();
    auto* displaced = FnvStartup::PromoteExterior(pExteriorBuffer, g_011c3c90.GetUInt(),
        pGridCellA->cells.Side(), cell, cell->cCellState == 5 || cell->cCellState == 6);
    if (displaced)
    {
        g_dataHandler->UnloadCell(displaced);
        bUpdateGridString = true;
    }
}
