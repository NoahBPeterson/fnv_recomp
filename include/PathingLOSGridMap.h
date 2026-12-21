#pragma once
#include "NiRefObject.h"

#include "BSSimpleArray.h"
#include "BSReadWriteLock.h"
#include "NavMeshPtr.h"
#include <stddef.h>

class PathingLocation;
class BGSLoadFormBuffer;
class BGSSaveGameBuffer;

// pdb: class PathingLOSGridMap, size 0x54, bases: NiRefObject, 6 members
class PathingLOSGridMap : public NiRefObject
{
public:
    struct LOSGridMap08
    {
        ~LOSGridMap08();

        int unk00;
        int unk04;
        int unk08;
        int unk0C;
    };

    struct LOSGridLock1C
    {
        ~LOSGridLock1C();

        int unk00;
    };

    virtual ~PathingLOSGridMap();
    bool SetLocationSeen(PathingLocation* location, bool seen);
    bool IsLocationSeen(PathingLocation* location);

    void __thiscall ClearMap();
    void __thiscall Initialize_006e0320(void* arCenter, float afRadius);
    void __thiscall Reset();
    void __thiscall FUN_006e02a0();
    void __thiscall Animation_ResetVtableAndFinishScriptRunLock();
    void* __thiscall FUN_006e0270(unsigned int flags);
    bool AddNavMeshes(const BSSimpleArray<NavMeshPtr>& meshes);
    void SaveGame(BGSSaveGameBuffer* buffer);
    void LoadGame(BGSLoadFormBuffer* buffer);

    void __thiscall SetLocation(void* p, float f);
    void* __thiscall DestroyAndFree(unsigned int flags);
    void DestroyElements();
    void* __thiscall DestroyElementsAndFree(unsigned int flags);

    LOSGridMap08 _pad0;
    float m_fCellSize;
    LOSGridLock1C m_1C;
    unsigned char _pad1[0x24];
    float fRadius;
    float savedValue;
    BSReadWriteLock lock;
};

static_assert(sizeof(void*) != 4 || offsetof(PathingLOSGridMap, m_1C) == 0x1c, "PC LOS center");
static_assert(sizeof(void*) != 4 || offsetof(PathingLOSGridMap, savedValue) == 0x48, "PC LOS saved value");
static_assert(sizeof(void*) != 4 || offsetof(PathingLOSGridMap, lock) == 0x4c, "PC LOS lock");
static_assert(sizeof(void*) != 4 || sizeof(PathingLOSGridMap) == 0x54, "PC LOS grid map");
