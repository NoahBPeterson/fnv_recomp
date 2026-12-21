#pragma once
#include "EDGE_EXTRA_INFO_TYPE.h"
#include <stddef.h>

class NavMeshInfo;
class TESFile;

// 00692870 shares its field writes with NavMeshClosedDoorInfo, but the
// resolved form here is a borrowed mesh-info pointer, not a door ID.
class NavMeshInfoTriangleReference
{
public:
    NavMeshInfo* m_pNavMeshInfo;
    unsigned short m_usTriangleIdentifier;

    NavMeshInfoTriangleReference() : m_pNavMeshInfo(nullptr), m_usTriangleIdentifier(0xffff) {}
    void LoadFormRef(void* owner, TESFile* file, const char* bytes);
    unsigned int SerializedSize() const;
};

class EdgeExtraInfo
{
public:
    EDGE_EXTRA_INFO_TYPE eType;
    NavMeshInfoTriangleReference Portal;

    EdgeExtraInfo();
    void LoadV5(TESFile* file, const char* bytes);
    void ReadFromFile(TESFile* file, const char* bytes);
    unsigned int GetSizeOfV5() const;
    unsigned int GetSizeOfV9() const;
    bool IsEdgeFlagSet();
    unsigned short GetEdgeExtraInfo_0068f2c0();
};

int __cdecl EdgeExtraInfo_GetSizeOfV0();

static_assert(sizeof(void*) != 4 || sizeof(NavMeshInfoTriangleReference) == 8, "PC triangle reference");
static_assert(sizeof(void*) != 4 || offsetof(EdgeExtraInfo, Portal) == 4, "PC edge portal");
static_assert(sizeof(void*) != 4 || sizeof(EdgeExtraInfo) == 12, "PC edge stride");
