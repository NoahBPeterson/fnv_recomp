// GridCellArray (004ba280). Slots point at cells owned by the data handler.
#include "BSRenderedTexture.h"
#include "BSProjectedShadows.h"
#include "NiRenderedTexture.h"
#include "NiRenderer.h"
#include "fnv_render_cleanup.h"
#include "fnv_startup_world.h"
#include "fnv_setting_globals.h"

char DAT_01189184 = 1;
void TESObjectCELL_InitStatics();
void TESObjectCELL_KillStatics();
bool WorldDataClearing();
namespace fnv_005546a0 { void TESObjectCELL_MoveExteriorWorld(void*); }

GridCellArray::GridCellArray(unsigned requested) : cells(requested)
{
    iDimension = cells.Side();
    worldCenter.x = worldCenter.y = worldCenter.z = 0.0f;
    DAT_01189184 = 1;
}

GridCellArray* FnvStartup::CreateWorldGrid()
{
    auto grid = std::make_unique<GridCellArray>(g_011c63cc.GetUInt());
    g_011c63cc.uValue.u = grid->GetGridDimension();
    return grid.release();
}

GridCellArray::~GridCellArray()
{
    KillAll();
    ClearCanopyShadowMaskTexture();
}

void GridCellArray::Init()
{
    GridArray::Init();
    TESObjectCELL_InitStatics();
}

void GridCellArray::KillAll()
{
    GridArray::KillAll();
    if (WorldDataClearing())
        TESObjectCELL_KillStatics();
}

GridCell* GridCellArray::Get(unsigned x, unsigned y) { return cells.Get(x, y); }
void GridCellArray::SetCellAt(unsigned x, unsigned y, TESObjectCELL* cell)
{
    if (cell)
        cells.Set(x, y, cell);
    else
        ClearTileExtraPair(x, y);
}
void GridCellArray::SetCellAtXY(unsigned x, unsigned y, GridCell* slot)
{
    if (slot)
        cells.Set(x, y, slot->pCell);
    else
        ClearTileExtraPair(x, y);
}

bool GridCellArray::SetGridPosition(int x, int y)
{
    if (!GridArray::SetGridPosition(x, y))
        return false;
    worldCenter.x = static_cast<float>(x) * 4096.0f;
    worldCenter.y = static_cast<float>(y) * 4096.0f;
    worldCenter.z = 0.0f;
    fnv_005546a0::TESObjectCELL_MoveExteriorWorld(&worldCenter);
    bLandAttached = false;
    return true;
}

void GridCellArray::Detach(unsigned x, unsigned y)
{
    auto* slot = Get(x, y);
    if (slot && slot->pCell)
    {
        slot->pCell->Detach(true);
        ClearTileExtraPair(x, y);
    }
}
void GridCellArray::ClearTileExtraPair(unsigned x, unsigned y)
{
    if (auto* slot = Get(x, y))
    {
        slot->pCell = nullptr;
        bLandAttached = false;
    }
}
void GridCellArray::MoveItem(unsigned x, unsigned y, unsigned toX, unsigned toY)
{
    cells.Move(x, y, toX, toY);
}
void GridCellArray::SwapTileExtraPair(unsigned x, unsigned y, unsigned toX, unsigned toY)
{
    cells.Swap(x, y, toX, toY);
}

void GridCellArray::ClearCanopyShadowMaskTexture()
{
    if (auto* texture = spTexRendered.m_pObject)
    {
        BSShaderManager_SetProjectedShadowMaskTexture(nullptr);
        if (auto* manager = BSShaderManager_GetTextureManager())
            manager->ReturnRenderedTexture(texture);
        spTexRendered = static_cast<BSRenderedTexture*>(nullptr);
        DAT_01189184 = 1;
    }
}
