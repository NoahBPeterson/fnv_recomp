#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include "NiStream.h"
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiNode.h"
#include "TileText.h"
#include "AutoMemContext.h"
#include "fnv_native_allocator.h"
#include "fnv_native_tile_lookup.h"
#include <algorithm>
#include <climits>
#include <new>
#include <unordered_map>
#include <vector>

extern NiFixedString* DAT_011f34cc;

namespace {
struct TileLockStorage
{
    CRITICAL_SECTION section;
    TileLockStorage() { InitializeCriticalSection(&section); }
    ~TileLockStorage() { DeleteCriticalSection(&section); }
};

struct TileUpdateGuard
{
    TileUpdateGuard() { AutoTileLock_AutoTileLock(); }
    ~TileUpdateGuard() { _FUN_00a04500(); }
};
}

CRITICAL_SECTION* GetTileUpdateLock()
{
    static TileLockStorage lock;
    return &lock.section;
}

void __cdecl AutoTileLock_AutoTileLock() { EnterCriticalSection(GetTileUpdateLock()); }
void __cdecl _FUN_00a04500() { LeaveCriticalSection(GetTileUpdateLock()); }

// PC 0x00a01630: retain the extra while reading its tile. This lookup
// checks only the object and its immediate parent; the interface callers
// that need to search farther already walk the ancestor chain themselves.
Tile* Tile::GetTileFromNode(NiAVObject* node)
{
    TileUpdateGuard lock;
    if (!node || !DAT_011f34cc)
        return nullptr;

    auto extra = node->FindExtraData(*DAT_011f34cc);
    if (!extra && node->m_pkParent)
        extra = node->m_pkParent->FindExtraData(*DAT_011f34cc);
    auto* tileExtra = dynamic_cast<Tile::Extra*>(extra.m_pObject);
    return tileExtra ? tileExtra->pTile : nullptr;
}

// The four tile-node builders use the same payload and normal C++ vtable.
Tile::Extra::Extra(Tile* tile, NiNode* node)
    : NiExtraData(NiFixedString("Tileptr")), pTile(tile), pNode(node)
{
}

// PC 0x00a0abe0: if still attached, repair the owning tile's parent before
// it releases its model reference. The NiExtraData base owns the key.
Tile::Extra::~Extra()
{
    // A0ABE0 skips all tile work for a severed entry. GetTileFromNode
    // takes the tile lock for its lookup when this entry is still attached.
    if (pTile) {
        pTile->pParent = Tile::GetTileFromNode(pNode ? pNode->m_pkParent : nullptr);
        pTile->spModel = static_cast<NiNode*>(nullptr);
        pTile = nullptr;
    }
}

void Tile::SeverExtraData()
{
    TileUpdateGuard lock;
    if (!spModel)
        return;
    // A node may outlive menu shutdown. Use the key stored at attachment
    // even after the menu's shared lookup handle has been cleared.
    auto extra = spModel->FindExtraData(NiFixedString("Tileptr"));
    auto* tileExtra = dynamic_cast<Extra*>(extra.m_pObject);
    if (tileExtra && tileExtra->pTile == this)
        tileExtra->pTile = nullptr;
}

void AttachTileExtra(Tile* tile, NiNode* node)
{
    if (!tile || !node)
        return;
    TileUpdateGuard lock;
    // A rejected insertion must not clear an existing model on the tile.
    NiPointer<Tile::Extra> extra(new Tile::Extra(nullptr, node));
    if (node->AddExtraData(extra.m_pObject))
        extra->pTile = tile;
}

#include "fnv_native_tile_release.inl"
