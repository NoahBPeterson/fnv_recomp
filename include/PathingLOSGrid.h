#pragma once
#include "BSSimpleArray.h"
#include "NavMeshPtr.h"
#include "NiLayoutCheck.h"
#include <stddef.h>

class BGSLoadGameBuffer;
class BGSSaveGameBuffer;
class NavMeshInfo;
class PathingLocation;
class PathingLOSMap;
template <class T> class NiPointer;

// The PC folds the handle reads into 00559450. Passing a map here borrows
// the handle; the scores and the mesh's triangle array remain externally owned.
class PathingLOSGridCell
{
public:
    bool allSeen;
    BSSimpleArray<signed char> results;
    NavMeshInfo* info;
    unsigned int identifier;

    PathingLOSGridCell();
    PathingLOSGridCell(NavMeshInfo* metadata, unsigned int index);
    ~PathingLOSGridCell();
    PathingLOSGridCell(const PathingLOSGridCell&) = delete;
    PathingLOSGridCell& operator=(const PathingLOSGridCell&) = delete;

    void Setup(NavMeshInfo* metadata, unsigned int index);
    void SaveGame(BGSSaveGameBuffer* buffer);
    void LoadGame(BGSLoadGameBuffer* buffer);

    bool ApplyTriFlags(const NiPointer<PathingLOSMap>& map);
    bool InitFromLookup(const NiPointer<PathingLOSMap>& map);
    bool IsLocationOnPath(PathingLocation* location);
    bool UpdateNavMeshResults(PathingLocation* location, bool seen);
};

class PathingLOSGrid
{
public:
    BSSimpleArray<PathingLOSGridCell*> cells;
    NavMeshInfo* info;

    PathingLOSGrid();
    explicit PathingLOSGrid(NavMeshInfo* metadata);
    explicit PathingLOSGrid(const NavMeshPtr& mesh);
    ~PathingLOSGrid();
    PathingLOSGrid(const PathingLOSGrid&) = delete;
    PathingLOSGrid& operator=(const PathingLOSGrid&) = delete;

    void SetInput(NavMeshInfo* metadata);
    void RebuildFromNavMesh(const NavMeshPtr& mesh);
    void SaveGame(BGSSaveGameBuffer* buffer);
    void LoadGame(BGSLoadGameBuffer* buffer);
    bool GetNavMesh(NavMeshPtr& mesh);
    bool SetLOSMapFromSeenTriangles(const NiPointer<PathingLOSMap>& map);
    bool SetSeenTrianglesFromLOSMap(const NiPointer<PathingLOSMap>& map);
    bool IsLocationSeen(PathingLocation* location);
    bool SetLocationSeen(PathingLocation* location, bool seen);
};

FNV_NI_LAYOUT_CHECK(LOSCellResults, offsetof(PathingLOSGridCell, results), 0x04, 0x08);
FNV_NI_LAYOUT_CHECK(LOSCellInfo, offsetof(PathingLOSGridCell, info), 0x14, 0x20);
FNV_NI_LAYOUT_CHECK(LOSCellID, offsetof(PathingLOSGridCell, identifier), 0x18, 0x28);
FNV_NI_LAYOUT_CHECK(LOSCellSize, sizeof(PathingLOSGridCell), 0x1c, 0x30);
FNV_NI_LAYOUT_CHECK(LOSGridInfo, offsetof(PathingLOSGrid, info), 0x10, 0x18);
FNV_NI_LAYOUT_CHECK(LOSGridSize, sizeof(PathingLOSGrid), 0x14, 0x20);
