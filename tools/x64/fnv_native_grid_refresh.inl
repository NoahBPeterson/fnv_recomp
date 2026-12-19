// TES::GridArrayLoad (00452ff0) is emitted by both matching variants.
// The native build owns this routine in tes.cpp, not in GridRefresh::Grid.
#include "TESSaveLoadGame.h"
#include "Menu.h"
#include "bhkWorld.h"
extern TESSaveLoadGame* g_TESSaveLoadGame;
extern BGSSaveLoadGame* g_BGSSaveLoadGame;
bhkWorld* __cdecl TESObjectCELL_ExteriorWorld();
namespace GridRefresh {
struct Cell { void TESObjectCELL_AttachModels(bool); };
}

void TES::GridArrayLoad()
{
    if (!pGridCellA || !pWorldSpace || !g_dataHandler || !g_BGSSaveLoadGame)
        return;
    if (iCurrentGridX < -32768 || iCurrentGridX > 32767 || iCurrentGridY < -32768 || iCurrentGridY > 32767)
        return;
    AutoMemContext context(static_cast<MEM_CONTEXT>(26), true, __FILE__, __LINE__);
    const auto side = pGridCellA->cells.Side();
    const int originX = iCurrentGridX - static_cast<int>(side / 2);
    const int originY = iCurrentGridY - static_cast<int>(side / 2);
    const bool defer = Menu::IsMenuVisible(static_cast<Interface::enumMenus>(0x3ef));

    g_BGSSaveLoadGame->SetDeferInitForms(true);
    if (auto* physics = TESObjectCELL_ExteriorWorld())
        physics->bhkWorld_StartBatchingAdds();
    for (unsigned x = 0; x < side; ++x)
        for (unsigned y = 0; y < side; ++y)
        {
            const int cx = originX + static_cast<int>(x), cy = originY + static_cast<int>(y);
            LoadGridCell(x, y, cx, cy);
            auto* cell = g_dataHandler->GetCellAtGridPosition(cx, cy, pWorldSpace, false);
            if (cell && cell->GetHasTempData() && IsBuffered(cell))
                AddToBuffer(cell);
        }
    if (auto* physics = TESObjectCELL_ExteriorWorld())
        physics->bhkWorld_StopBatchingAdds(false);

    // PC 004534f0 is empty; 00858af0 immediately returns through 0047c850.
    // The queued-data call and the BGS initialization are separate.
    if (g_TESSaveLoadGame && g_TESSaveLoadGame->m_pInitArray)
        g_TESSaveLoadGame->LoadQueuedData(false);
    g_BGSSaveLoadGame->SetDeferInitForms(false);
    if (!g_BGSSaveLoadGame->GetSaveGameLoading())
        g_BGSSaveLoadGame->InitForms(false);

    if (auto* physics = TESObjectCELL_ExteriorWorld())
        physics->bhkWorld_StartBatchingAdds();
    for (unsigned x = 0; x < side && pWorldSpace; ++x)
        for (unsigned y = 0; y < side && pWorldSpace; ++y)
        {
            auto* cell = g_dataHandler->GetCellAtGridPosition(originX + static_cast<int>(x),
                originY + static_cast<int>(y), pWorldSpace, false);
            if (!cell || !cell->GetHasTempData())
                continue;
            if (cell->cCellState == 5)
            {
                reinterpret_cast<GridRefresh::Cell*>(cell)->TESObjectCELL_AttachModels(!defer);
                AddToBuffer(cell);
                if (auto* node = cell->Get3D_00545cb0())
                {
                    node->UpdateProperties();
                    if (!node->m_kChildren.m_usESize)
                    {
                        NiUpdateData update(0.0f, false, false);
                        node->NiAVObject::Update(update);
                    }
                }
            }
            listLastLoadedExteriors.AddHead(cell);
        }
    if (auto* physics = TESObjectCELL_ExteriorWorld())
        physics->bhkWorld_StopBatchingAdds(false);
    BSShaderManager_SetProjectedShadowMaskTexture(nullptr);
    GridCellArray_SetRecreateCanopyShadowMaskTexture(1);
}
