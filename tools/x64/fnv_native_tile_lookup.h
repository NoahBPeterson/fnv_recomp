#pragma once

class NiNode;
class Tile;
class InterfaceManager;
struct _RTL_CRITICAL_SECTION;

// The same pointer-width child link is used by the UI and by destruction.
class NiTListItem_Tile___ {
public:
    NiTListItem_Tile___* next;
    NiTListItem_Tile___* previous;
    Tile* tile;
};

_RTL_CRITICAL_SECTION* GetTileUpdateLock();
void __cdecl AutoTileLock_AutoTileLock();
void __cdecl _FUN_00a04500();
void AttachTileExtra(Tile* tile, NiNode* node);

// Shared by the native destructor and the UI update paths. All addresses
// here are pointers; trait ids, time stamps and flags stay 32-bit.
void Interface_TileIsBeingDeleted(Tile* tile);
void Tile_AddDirtyTile(Tile* tile);
void Tile_AddHibernatingTile(Tile* tile);
Tile* Tile_GetNextDirtyTile(bool remove);
void Tile_CheckHibernatingTiles();
void Tile_PromoteHibernators();
namespace FnvTile {
void QueueModel(Tile*);
void RemoveModel(Tile*);
unsigned ModelCount();
Tile* ModelAt(unsigned);
void ClearModels();
// PC 0x00706c20. Use the manager's named members, never an integer view
// of the old +0xbc/+0xcc/+0xd4 slots.
template<class Manager>
void ForgetTile(Manager* manager, Tile* tile)
{
    if (manager) {
        if (manager->pActiveTile == tile) {
            manager->pActiveTile = nullptr;
            manager->pActiveMenu = nullptr;
        }
        if (manager->pTile0D4 == tile) {
            manager->pTile0D4 = nullptr;
            manager->pMenu0D8 = nullptr;
        }
        if (manager->pActiveTileAlt == tile)
            manager->pActiveTileAlt = nullptr;
    }
    RemoveModel(tile);
}
unsigned PendingCount();
unsigned HibernatingCount();
void ClearHibernating();
void ClearFades();
struct Fade {
    float start, end;
    unsigned time;
    float duration;
    int trait;
    Tile* tile;
    int type;
};
struct FadeLink {
    Fade* item;
    FadeLink* next;
};
extern FadeLink fades;
Fade* NewFade();
void AddFade(Fade*);
void RemoveFade(Fade*);
}
