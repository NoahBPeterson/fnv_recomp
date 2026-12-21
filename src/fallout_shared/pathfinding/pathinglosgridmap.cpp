#define FNV64_NIPOINTER_INLINE_READS
#include "../../../include/NiRefObject.h"
#include "../../../include/PathingLocation.h"
#include "../../../include/TESConditionItem.h"
#include "../../../include/PathingLOSGridMap.h"
#include "../../../include/PathingLOSGrid.h"
#include "../../../include/PathingGridArrays.inl"
#include "../../../include/NiTMapLookup.inl"
#include "../../../include/NiTMapIteration.inl"
#include "../../../include/PathingLOSMap.h"
#include "../../../include/BGSSaveFormBuffer.h"
#include "../../../include/BGSLoadFormBuffer.h"
#include "../../../include/BSSimpleArray.h"
#include "../../../include/GO.h"
#include "../../../include/NavMesh.h"
#include "../../../include/NavMeshInfo.h"
#include "../../../include/NiPointer.h"
#include "../../../include/NiAVObject.h"
#include "../../../include/BGSSaveGameBuffer.h"
#include "../../../include/DummyPointerMap.h"
#include "../../../include/TES.h"

// src/fallout_shared/pathfinding/pathinglosgridmap.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/fallout shared/pathfinding/pathinglosgridmap.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

struct FUN_006e0590_shell
{
    void ForwardCall_006e0590();
};

struct FUN_006e10a0_shell
{
    void BSSimpleArray_char_1024_dtor();
};

// @fnv 0x006e0590
// src: GUESS 0x006e0590 (confidence: low)
// pdb: PathingLOSGridCell::~PathingLOSGridCell | PathingLOSGridMap.obj | debug, object-file gap fill, medium
void FUN_006e0590_shell::ForwardCall_006e0590()
{
    ((FUN_006e10a0_shell*)(reinterpret_cast<char*>(this) + 4))->BSSimpleArray_char_1024_dtor();
}

// @fnv 0x006a62f0
template <>
signed char& __thiscall BSSimpleArray<signed char>::GetAt(unsigned int index)
{
    return *(pBuffer + index);
}

// @fnv 0x006e0ed0
// pdb: BSSimpleArray<char,1024>::GetAt | PathingLOSGridMap.obj | debug, call graph, high
// pdb params: aiIndex
template <>
signed char& __thiscall BSSimpleArray<signed char>::GetElement(unsigned int aiIndex)
{
    return GetAt(aiIndex);
}


// @fnv 0x006e08f0
bool PathingLOSGrid::GetNavMesh(NavMeshPtr& mesh)
{
    return info && info->ResolveNavMesh(mesh);
}

void __cdecl _delete(void*, unsigned int);
// Calls FUN_006e02a0, then frees this with _delete when flags has bit 0 set, and returns this.
// @fnv 0x006e0270
// pdb: PathingLOSGridMap::`scalar deleting destructor' | PathingLOSGridMap.obj | retail, vtable slot, high
void* __thiscall PathingLOSGridMap::FUN_006e0270(unsigned int flags)
{
    this->FUN_006e02a0();
    if (flags & 1)
        _delete(this, 0x54);
    return this;
}

void __cdecl operator delete(void*);
// Calls FUN_006e04b0, frees this with operator delete when flags has bit 0 set, and returns this.
// @fnv 0x006e0480
// pdb: PathingLOSGrid::`scalar deleting destructor' | PathingLOSGridMap.obj | debug, object-file gap fill, medium
void* __thiscall PathingLOSGridMap::FUN_006e0480(unsigned int flags)
{
    FUN_006e04b0();
    if (flags & 1)
        ::operator delete(this);
    return this;
}

struct FUN_006e0560_shell : FUN_006e0590_shell
{
    void* __thiscall DestroyIfFlagged(unsigned int);
};
// @fnv 0x006e0560
// pdb: PathingLOSGridCell::`scalar deleting destructor' | PathingLOSGridMap.obj | debug, object-file gap fill, medium
void* __thiscall FUN_006e0560_shell::DestroyIfFlagged(unsigned int flags)
{
    ForwardCall_006e0590();
    if (flags & 1)
        ::operator delete(this);
    return this;
}


// The map at +8 is NiTMap<unsigned int, PathingLOSGrid*> (PC vtable 0106ceb8).
typedef NiTMap<unsigned int, PathingLOSGrid*> PathingLOSGridTable;

static bool FindLOSGrid(PathingLOSGridMap* owner, PathingLocation* location, PathingLOSGrid*& grid)
{
    const NavMeshInfo* info = location->pNavMesh;
    if (!info || location->GetShortValueAtOffset24() == 0xffff)
        return false;
    return reinterpret_cast<PathingLOSGridTable*>(&owner->_pad0)->GetAt(info->NavMeshID, grid);
}

// @fnv 0x006e0bc0
bool PathingLOSGridMap::SetLocationSeen(PathingLocation* location, bool seen)
{
    PathingLOSGrid* grid = 0;
    return FindLOSGrid(this, location, grid) && grid->SetLocationSeen(location, seen);
}

extern "C"
{
    void __declspec(dllimport) __stdcall vprintf(const char*, void*);
}
extern int DAT_0106cef8;
struct AX
{
    void __thiscall BSSimpleArray_float_1024_InitialSetup(unsigned int, unsigned int);
};
struct FUN_006e1020_shell : AX
{
    FUN_006e1020_shell* __thiscall BSSimpleArray_PathingLOSGridCell_1024_BSSimpleArray_PathingLOSGridCell_1024();
};
// Sets the object's vtable pointer to DAT_0106cef8, calls FUN_006b3eb0 with 0, 0, and returns this.
// @fnv 0x006e1020
// src: COMMUNITY 0x006e1020
// pdb: BSSimpleArray<PathingLOSGridCell *,1024>::BSSimpleArray<PathingLOSGridCell *,1024> | PathingLOSGridMap.obj | debug, call graph, medium
FUN_006e1020_shell* __thiscall FUN_006e1020_shell::BSSimpleArray_PathingLOSGridCell_1024_BSSimpleArray_PathingLOSGridCell_1024()
{
    *reinterpret_cast<unsigned int**>(this) = reinterpret_cast<unsigned int*>(&DAT_0106cef8);
    BSSimpleArray_float_1024_InitialSetup(0, 0);
    return this;
}

struct FUN_006e0190
{
    unsigned char b0;
    char pad[3];
    BSSimpleArray<signed char> m;
    int i14;
    int i18;
    FUN_006e0190();
};
// Initializes the embedded object, sets b0 and i14 to 0 and i18 to -1.
// @fnv 0x006e0190
// pdb: PathingLOSGridCell::PathingLOSGridCell | PathingLOSGridMap.obj | debug, object-file gap fill, medium
FUN_006e0190::FUN_006e0190()
{
    b0 = 0;
    i14 = 0;
    i18 = -1;
}

// @fnv 0x006e05b0
// pdb: PathingLOSGridMap::ClearSeen | PathingLOSGridMap.obj | debug, object-file gap fill, medium
void __thiscall PathingLOSGridMap::Reset()
{
    m_fCellSize = 0.0f;
    ClearMap();
    Initialize_006e0320(&m_1C, fRadius);
}

void* __cdecl operator new(unsigned int);
struct SetAtHelper
{
    void SetAt(unsigned int, unsigned int);
};
struct FUN_006e0e80
{
    char d[0x14];
    FUN_006e0e80();
};
struct FUN_006e0480
{
    ~FUN_006e0480();
    void Lst0044_Data00D4_Arr0004_Load(BGSLoadFormBuffer*);
};
struct FUN_006e0d20_t
{
    void Lst0044_Data00D4_Load(BGSLoadFormBuffer* apLoadGameBuffer);
};

// @fnv 0x006e0d20
// src: COMMUNITY 0x006e0d20
// pdb: PathingLOSGrid::Setup | PathingLOSGridMap.obj | retail, object-file run extension, low
// pdb note: debug build links it to PathingLOSGridMap::LoadGame
// pdb params: apNavMeshInfo
// pdb locals: spmesh
void FUN_006e0d20_t::Lst0044_Data00D4_Load(BGSLoadFormBuffer* apLoadGameBuffer)
{
    unsigned int isaveGameCount = apLoadGameBuffer->ReadElementCount();
    for (unsigned int iloop = 0; iloop < isaveGameCount; iloop++)
    {
        bool bremove = false;
        FUN_006e0480* ppathingLOSGrid = (FUN_006e0480*)new FUN_006e0e80;
        unsigned int inavmeshID;
        apLoadGameBuffer->ReadFormIdentifier(static_cast<void*>(&inavmeshID));
        ppathingLOSGrid->Lst0044_Data00D4_Arr0004_Load(apLoadGameBuffer);
        if (inavmeshID == 0)
            bremove = true;
        if (!bremove)
            ((SetAtHelper*)((char*)this + 8))->SetAt(inavmeshID, (unsigned int)ppathingLOSGrid);
        else
            delete ppathingLOSGrid;
    }
    apLoadGameBuffer->ReadTypedData((char*)this + 0x18, 4U);
    apLoadGameBuffer->ReadTypedData((char*)this + 0x44, 4U);
    apLoadGameBuffer->ReadTypedData((char*)this + 0x48, 4U);
    ((PathingLocation*)((char*)this + 0x1c))->LoadGame(apLoadGameBuffer);
}

struct FUN_00aa6060_shell
{
    void __thiscall AcquireLock();
};
struct FUN_00aa62e0_shell
{
    void __thiscall BSReadWriteLock_UnlockWrite();
};
// Calls AcquireLock on the object at offset 0x4c, deletes every value in the map at offset 8, then calls RemoveAll and FUN_00aa62e0.
// @fnv 0x006e03e0
// pdb: PathingLOSGridMap::Clear | PathingLOSGridMap.obj | debug, object-file gap fill, medium
// pdb locals: it, inavmeshID, pgrid
void PathingLOSGridMap::ClearMap()
{
    ((FUN_00aa6060_shell*)((char*)this + 0x4c))->AcquireLock();
    void* position = ((PathingLOSGridTable*)((char*)this + 8))->GetFirstPos();
    while (position)
    {
        unsigned int key = 0;
        ::FUN_006e0480* value = 0;
        ((PathingLOSGridTable*)((char*)this + 8))->GetNext(position, key, (PathingLOSGrid*&)value);
        delete value;
    }
    ((PathingLOSGridTable*)((char*)this + 8))->RemoveAll();
    ((FUN_00aa62e0_shell*)((char*)this + 0x4c))->BSReadWriteLock_UnlockWrite();
}

struct FUN_006df9c0_shell
{
    unsigned char m_byte;
    unsigned char pad[3];
    BSSimpleArray<signed char> m_aiIndexedValues;
    unsigned char pad2[0x14];

    void __thiscall PathingLOSGridCell_SaveGame(BGSSaveGameBuffer*);
};

// Saves the byte, a 4-byte value at offset 0x18, and, when m_byte is zero, the count and each element returned by FUN_006e0ed0.
// @fnv 0x006df9c0
// src: XBOX_DEBUG_PDB 0x006df9c0
// pdb: PathingLOSGridCell::SaveGame | PathingLOSGridMap.obj | debug, call graph, high
// pdb params: apSaveGameBuffer
// pdb locals: isaveGameCount, i, cindex
void __thiscall FUN_006df9c0_shell::PathingLOSGridCell_SaveGame(BGSSaveGameBuffer* apSaveGameBuffer)
{
    apSaveGameBuffer->SaveData(this, 1, 0);
    apSaveGameBuffer->SaveData((void*)((char*)this + 0x18), 4, 0);

    if (!m_byte)
    {
        unsigned int count;

        count = ((char*)this + 4) ? m_aiIndexedValues.GetSize() : 0;
        apSaveGameBuffer->SaveVariableSizedValue(count);

        for (unsigned int i = 0; i < count; ++i)
        {
            void* data = &m_aiIndexedValues.GetElement(i);
            apSaveGameBuffer->SaveData(data, 1, 0);
        }
    }
}

template <>
void __thiscall BSSimpleArray<signed char>::SetSize(unsigned int, bool);

struct FormLoadEntry
{
    bool m_bIsLoaded;
    unsigned char pad0[3];
    BSSimpleArray<signed char> index;

    void __thiscall LoadForm(BGSLoadFormBuffer*);
};

// Reads a byte and four bytes into the object, then, if the flag is unset, reads a count and that many single bytes into indexed entries.
// @fnv 0x006dfa70
// pdb: PathingLOSGridCell::LoadGame | PathingLOSGridMap.obj | debug, object-file gap fill, medium
// pdb params: apLoadGameBuffer
// pdb locals: isaveGameCount, i, cindex
void __thiscall FormLoadEntry::LoadForm(BGSLoadFormBuffer* apLoadGameBuffer)
{
    apLoadGameBuffer->ReadTypedData(this, 1U);
    apLoadGameBuffer->ReadTypedData(reinterpret_cast<char*>(this) + 0x18, 4U);

    if (!m_bIsLoaded)
    {
        unsigned int isaveGameCount = apLoadGameBuffer->ReadElementCount();

        index.SetSize(isaveGameCount, true);

        for (unsigned int i = 0; i < isaveGameCount; ++i)
        {
            signed char* cindex = &index.GetElement(i);

            apLoadGameBuffer->ReadTypedData(cindex, 1U);
        }
    }
}

// @fnv 0x006e10c0
// pdb: PathingLOSGridMap::SaveGame | PathingLOSGridMap.obj | retail, object-file run extension, low
// pdb note: debug build links it to BSSimpleArray<char,1024>::SetSize
// pdb params: apSaveGameBuffer
// pdb locals: isaveGameBufferPos, isaveGameCount, it, ppathingLOSGrid, inavmeshID
template <>
void __thiscall BSSimpleArray<signed char>::SetSize(unsigned int uiNewSize, bool abShrinkCapacity)
{
    if (uiNewSize == 0)
    {
        Clear(abShrinkCapacity);
    }
    else if (uiNewSize > SimpleArrayStorage)
    {
        if (SimpleArrayStorage == 0)
        {
            pBuffer = _Allocate(uiNewSize);
            SimpleArrayStorage = uiNewSize;
        }
        else
        {
            ReallocateStorage(uiNewSize, iSize);
            SimpleArrayStorage = uiNewSize;
        }

        InitializeItems(pBuffer + iSize, uiNewSize - iSize);
        iSize = uiNewSize;
    }
    else if (uiNewSize < iSize)
    {
        ReleaseElements(pBuffer + uiNewSize, iSize - uiNewSize);
        iSize = uiNewSize;

        if (abShrinkCapacity && uiNewSize <= (SimpleArrayStorage >> 2))
        {
            ReallocateStorage(uiNewSize, uiNewSize);
            SimpleArrayStorage = uiNewSize;
        }
    }
    else
    {
        InitializeItems(pBuffer + iSize, uiNewSize - iSize);
        iSize = uiNewSize;
    }
}

struct Lock
{
    void Enter();
    void Leave();
};

struct FUN_006e0730
{
    unsigned char data[20];
    FUN_006e0730(NiPointer<NavMesh>*);
};

struct FUN_006dfba0_shell
{
    void __thiscall RebuildFromNavMesh(NiPointer<NavMesh>*);
};

struct FUN_006e05f0_shell
{
    bool __thiscall AddNavMeshes(BSSimpleArray<NiPointer<NavMesh> >*);
};

// @fnv 0x006e05f0
// pdb: PathingLOSGridMap::Setup | PathingLOSGridMap.obj | debug, object-file gap fill, medium
// pdb params: aNavMeshes
// pdb locals: i, spmesh, pgrid
bool FUN_006e05f0_shell::AddNavMeshes(BSSimpleArray<NiPointer<NavMesh> >* aArg)
{
    reinterpret_cast<Lock*>(reinterpret_cast<unsigned char*>(this) + 0x4c)->Enter();

    for (unsigned int index = 0; index < aArg->GetSize(); ++index)
    {
        NiPointer<NavMesh> ptrNavMesh2(aArg->GetAt((int)index));
        unsigned int navMeshID = 0;

        if (!reinterpret_cast<DummyPointerMap*>(reinterpret_cast<unsigned char*>(this) + 8)
                 ->GetAt(reinterpret_cast<NavMesh*>(static_cast<unsigned int>(reinterpret_cast<GO&>(ptrNavMesh2)))->GetHavokWorldObjectCountInSceneGraph_0084e3a0(),
                         navMeshID))
        {
            navMeshID = reinterpret_cast<unsigned int>(new FUN_006e0730(&ptrNavMesh2));

            reinterpret_cast<SetAtHelper*>(reinterpret_cast<unsigned char*>(this) + 8)
                ->SetAt(reinterpret_cast<NavMesh*>(static_cast<unsigned int>(reinterpret_cast<GO&>(ptrNavMesh2)))->GetHavokWorldObjectCountInSceneGraph_0084e3a0(), navMeshID);
        }
        else
        {
            reinterpret_cast<FUN_006dfba0_shell*>(navMeshID)->RebuildFromNavMesh(
                reinterpret_cast<NiPointer<NavMesh>*>(&ptrNavMesh2));
        }
    }

    reinterpret_cast<Lock*>(reinterpret_cast<unsigned char*>(this) + 0x4c)->Leave();
    return true;
}

// @fnv 0x006df440
bool PathingLOSGridCell::InitFromLookup(const NiPointer<PathingLOSMap>& map)
{
    char* scores = map.m_pObject->GetTriangleScore(info->NavMeshID);
    if (!scores)
        return false;
    NavMeshPtr mesh;
    if (!info->ResolveNavMesh(mesh))
        return false;
    const BSSimpleArray<unsigned short>* triangles = mesh->GetTrianglesForGridCell(identifier);
    if (!triangles)
        return false;
    results.Clear(false);
    results.SetSize(triangles->iSize, true);
    allSeen = true;
    for (unsigned int i = 0; i < triangles->iSize; ++i)
    {
        results.GetAt(i) = scores[triangles->pBuffer[i]];
        if (results.GetAt(i) <= 0 || results.GetAt(i) == 0x7f)
            allSeen = false;
    }
    if (allSeen)
        results.Clear(true);
    return true;
}


class B6E01D0Array
{
  public:
    B6E01D0Array(int iGrowBy);
    ~B6E01D0Array();

    void* m_pData;
    int m_uiLogicalSize;
    int m_iCapacity;
    int m_iGrowBy;
};


class B6E01D0Matrix
{
  public:
    B6E01D0Matrix();

    float m_afEntry0;
    float m_afEntry1;
    float m_afEntry2;
};

class FUN_006e01d0_cls : public NiRefObject
{
  public:
    FUN_006e01d0_cls();
    virtual ~FUN_006e01d0_cls();

    B6E01D0Array m_kNodeArray;
    float m_fCost;
    PathingLocation m_kGoal;
    float m_fHitDistance;
    float m_fTime;
    B6E01D0Matrix m_kTransform;
};

// Constructs the solution object, initializing its array with grow-by 0x25 and zeroing cost, time and related floats.
// @fnv 0x006e01d0
// pdb: PathingLOSGridMap::PathingLOSGridMap | PathingLOSGridMap.obj | debug, object-file gap fill, medium
FUN_006e01d0_cls::FUN_006e01d0_cls() : m_kNodeArray(0x25), m_fCost(0.0f), m_fHitDistance(0.0f), m_fTime(0.0f)
{}

struct Loc14
{
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    Loc14();
    ~Loc14();
};


struct Sub4c
{
    int unk00;
    void AcquireLock();
    void BSReadWriteLock_UnlockWrite();
};

unsigned char __cdecl Pathing_FindConnectedNavmeshesForLocation(void* aLocation, float afRadius, Loc14* apRetNavMeshes);


// @fnv 0x006e0320
// src: COMMUNITY 0x006e0320
// pdb: PathingLOSGridMap::Initialize | PathingLOSGridMap.obj | retail, object-file run extension, high
// pdb params: arCenter, afRadius
// pdb locals: navmeshes
void PathingLOSGridMap::Initialize_006e0320(void* arCenter, float afRadius)
{
    reinterpret_cast<Sub4c*>(reinterpret_cast<char*>(this) + 0x4c)->AcquireLock();
    *reinterpret_cast<PathingLocation*>(&m_1C) = *static_cast<const PathingLocation*>(arCenter);
    fRadius = afRadius;
    Loc14 locResult;
    if (Pathing_FindConnectedNavmeshesForLocation(&m_1C, afRadius, &locResult) != 0)
    {
        reinterpret_cast<FUN_006e05f0_shell*>(this)->AddNavMeshes(
            reinterpret_cast<BSSimpleArray<NiPointer<NavMesh> >*>(&locResult));
    }
    else
    {
        fRadius = 0.0f;
    }
    reinterpret_cast<Sub4c*>(reinterpret_cast<char*>(this) + 0x4c)->BSReadWriteLock_UnlockWrite();
}


struct LOSLock
{
    void Lock();
    void Unlock();
};

struct LOSGridOwner
{
    int unk00;
    int unk04;
    PathingLOSGridTable kMap;
    int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    LOSLock kLock;

    bool UpdateNavMeshes(NiPointer<PathingLOSMap>& arTarget);
};

// @fnv 0x006e07a0
// pdb: PathingLOSGridMap::SetLOSMapFromSeenTriangles | PathingLOSGridMap.obj | debug, object-file gap fill, medium
// pdb params: aspLOSMap
// pdb locals: loadedNavMeshes, it, navMeshID, spmesh, pgrid
bool LOSGridOwner::UpdateNavMeshes(NiPointer<PathingLOSMap>& arTarget)
{
    kLock.Lock();
    BSSimpleArray<NavMeshPtr> loadedNavMeshes;
    void* pPos3;
    for (pPos3 = kMap.GetFirstPos(); pPos3;)
    {
        PathingLOSGrid* pInfo;
        unsigned int uiKey;
        kMap.GetNext(pPos3, uiKey, pInfo);
        NavMeshPtr mesh;
        if (pInfo->GetNavMesh(mesh))
            loadedNavMeshes.AppendValue(mesh);
    }
    arTarget.m_pObject->BuildNavMeshMap(loadedNavMeshes);
    for (pPos3 = kMap.GetFirstPos(); pPos3;)
    {
        PathingLOSGrid* pInfo2;
        unsigned int uiKey2;
        kMap.GetNext(pPos3, uiKey2, pInfo2);
        NavMeshPtr mesh;
        if (pInfo2->GetNavMesh(mesh))
            pInfo2->SetLOSMapFromSeenTriangles(arTarget);
    }
    kLock.Unlock();
    return true;
}

struct GridEntryX
{
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    GridEntryX(const NavMeshInfo* apInfo);
};

struct EntryMapX
{
    bool GetAt(unsigned int auiKey, GridEntryX*& arVal) const;
    void SetAt(unsigned int auiKey, GridEntryX* apVal);
};

struct LockX
{
    void Lock();
    void Unlock();
};

void* __cdecl operator new(unsigned int);

// Local PathingLOSGridMap fallback: the shared header lacks this update method and the lock at +0x4c.
struct LOSGridUpdateState
{
    int unk00;
    int unk04;
    EntryMapX kMap;
    int unk0C;
    int unk10;
    int unk14;
    float fValue;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    LockX kLock;

    bool UpdateFromNavMeshArray(const NiPointer<PathingLOSMap>& arArray);
};

// Locks the map, creates or finds a GridEntryX per nav mesh and updates it, then stores the array value in fValue and unlocks.
// @fnv 0x006e0920
// pdb: PathingLOSGridMap::SetSeenTrianglesFromLOSMap | PathingLOSGridMap.obj | debug, object-file run extension, low
// pdb params: aspLOSMap
// pdb locals: i, spmesh, pgrid
bool LOSGridUpdateState::UpdateFromNavMeshArray(const NiPointer<PathingLOSMap>& arNavMeshArray)
{
    kLock.Lock();
    for (unsigned int i6 = 0; i6 < arNavMeshArray.m_pObject->NavMeshes.iSize; i6++)
    {
        NavMeshPtr spNavMesh2(arNavMeshArray.m_pObject->NavMeshes.pBuffer[i6]);
        GridEntryX* pEntry = 0;
        if (!kMap.GetAt(spNavMesh2->iFormID, pEntry))
        {
            pEntry = new GridEntryX(spNavMesh2->GetNavMeshInfo_0068efb0());
            kMap.SetAt(spNavMesh2->iFormID, pEntry);
        }
        reinterpret_cast<PathingLOSGrid*>(pEntry)->SetSeenTrianglesFromLOSMap(arNavMeshArray);
    }
    fValue = arNavMeshArray.m_pObject->GetRatio();
    kLock.Unlock();
    return true;
}

class C6E0A90List
{
  public:
    C6E0A90List();
    ~C6E0A90List();

    int unk00;
    int unk04;
    int unk08;
    int unk0C;
};

class FUN_006e0a90 : public C6E0A90List
{
  public:
    FUN_006e0a90(const FUN_006e0a90& kOther);

    void CopyFrom(const FUN_006e0a90& kOther);

    int m_iArrayLength;
};

// @fnv 0x006e0a90
FUN_006e0a90::FUN_006e0a90(const FUN_006e0a90& kOther)
{
    m_iArrayLength = 0;
    CopyFrom(kOther);
}

// @fnv 0x006e0b00
float PathingLOSMap::GetRatio() const
{
    unsigned int total = iTotalTrianglesSeen + iTotalTrianglesUnseen;
    return total ? static_cast<float>(static_cast<double>(iTotalTrianglesSeen) / total) : 1.0f;
}

// @fnv 0x006e0b50
bool PathingLOSGridMap::IsLocationSeen(PathingLocation* location)
{
    PathingLOSGrid* grid = 0;
    return FindLOSGrid(this, location, grid) && grid->IsLocationSeen(location);
}

struct LoadBufferEx
{
    unsigned int __thiscall StartVariableSizedValue();
    void __thiscall FUN_00865db0(unsigned int aiFormID, unsigned int aiUnusuedMetaDataArg);
    void __thiscall SaveVariableSizedValue_00865ff0(unsigned int aiVariableValue, unsigned int aiPosition);
    void __thiscall FUN_00865e50(void* value, unsigned int size, unsigned int flags);
};
struct PathingCell
{
    void __thiscall WriteToBuffer(LoadBufferEx* buffer);
};
struct CellMap
{
    unsigned int unk00;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    void* __thiscall FUN_004b9ba0();
    void __thiscall FUN_006b7f20(void*& position, unsigned int& key, PathingCell*& value);
};
struct CellData
{
    virtual void LoadGame(LoadBufferEx* buffer);
    unsigned int unk04, unk08, unk0c, unk10, unk14;
    unsigned int unk18, unk1c, unk20, unk24;
};
struct PathingGrid
{
    unsigned int unk00;
    unsigned int unk04;
    CellMap cells;
    unsigned int unk18;
    CellData metadata;
    unsigned int unk44;
    unsigned int unk48;

    void SaveGame(LoadBufferEx* buffer);
};
// @fnv 0x006e0c40
// pdb: PathingLOSGrid::~PathingLOSGrid | PathingLOSGridMap.obj | retail, object-file run extension, low
// pdb note: debug build links it to PathingLOSGridMap::SaveGame
// pdb locals: i
void PathingGrid::SaveGame(LoadBufferEx* buffer)
{
    unsigned int writtenCount = 0;
    unsigned int startOffset = buffer->StartVariableSizedValue();
    void* position = cells.FUN_004b9ba0();
    while (position != 0)
    {
        PathingCell* cell = 0;
        unsigned int key;
        cells.FUN_006b7f20(position, key, cell);
        if (cell != 0)
        {
            buffer->FUN_00865db0(key, 0);
            cell->WriteToBuffer(buffer);
            writtenCount++;
        }
    }
    buffer->SaveVariableSizedValue_00865ff0(writtenCount, startOffset);
    buffer->FUN_00865e50(&unk18, 4, 0);
    buffer->FUN_00865e50(&unk44, 4, 0);
    buffer->FUN_00865e50(&unk48, 4, 0);
    metadata.LoadGame(buffer);
}

// @fnv 0x006df780
bool PathingLOSGridCell::UpdateNavMeshResults(PathingLocation* location, bool seen)
{
    NavMeshPtr mesh;
    if (!info->ResolveNavMesh(mesh))
        return false;
    const BSSimpleArray<unsigned short>* triangles = mesh->GetTrianglesForGridCell(identifier);
    if (allSeen)
    {
        if (seen)
            return true;
        allSeen = false;
        results.SetSize(triangles->iSize, true);
        for (unsigned int i = 0; i < triangles->iSize; ++i)
            results.GetAt(i) = triangles->pBuffer[i] == location->GetShortValueAtOffset24() ? -1 : 1;
        return true;
    }
    if (triangles->iSize != results.iSize)
        return false;
    for (unsigned int i = 0; i < triangles->iSize; ++i)
    {
        if (triangles->pBuffer[i] == location->GetShortValueAtOffset24())
        {
            results.GetAt(i) = seen ? 1 : -1;
            return true;
        }
    }
    return false;
}

// Destructor of an owning array: delete every element, then the base array frees its storage.

class E04B0Element
{
  public:
    ~E04B0Element();

    int unk00;
};

class E04B0Array
{
  public:
    ~E04B0Array();
    unsigned int GetSize();
    E04B0Element*& GetAt(unsigned int uiIndex) const;

    void* m_pBuffer;
    unsigned int m_uiCapacity;
    unsigned int m_uiSize;
};

class FUN_006e04b0 : public E04B0Array
{
  public:
    ~FUN_006e04b0();
};

// Destructor that iterates over the array and deletes each element pointer returned by GetAt.
// @fnv 0x006e04b0
// pdb: PathingLOSGrid::~PathingLOSGrid | PathingLOSGridMap.obj | debug, object-file gap fill, medium
// pdb locals: i
FUN_006e04b0::~FUN_006e04b0()
{
    for (unsigned int i = 0; i < GetSize(); i++)
        delete GetAt(i);
}

namespace fnv_006e0730 {
class C6E0730List
{
  public:
    C6E0730List();
    ~C6E0730List();

    int unk00;
    int unk04;
    int unk08;
    int unk0C;
};

class FUN_006e0730 : public C6E0730List
{
  public:
    FUN_006e0730(const FUN_006e0730& kOther);

    void CopyFrom(const FUN_006e0730& aspNavMesh);

    int m_iArrayLength;
};

// @fnv 0x006e0730
// pdb: PathingLOSGrid::PathingLOSGrid | PathingLOSGridMap.obj | debug, object-file gap fill, medium
// pdb params: aspNavMesh
FUN_006e0730::FUN_006e0730(const FUN_006e0730& kOther)
{
    m_iArrayLength = 0;
    CopyFrom(kOther);
}
}  // namespace fnv_006e0730


struct FormLoadEntry;



// The approved header set does not yet contain NavMeshLookupView_00693d70.h.
// 0x00693d70 is the NavMeshInfoMap lookup (map at +0x1c), not the static Pathing utility.
struct NavMeshLookupView_00693d70
{
    NavMeshInfo* FindReferenceByFormId();
};

extern unsigned int _data_011c16bc;
int g_TES;

// @fnv 0x006e0070
// src: COMMUNITY 0x006e0070
// pdb: PathingLOSGridMap::PathingLOSGridMap | PathingLOSGridMap.obj | retail, object-file run extension, low
// pdb note: debug build links it to PathingLOSGrid::LoadGame
void FUN_006e0480::Lst0044_Data00D4_Arr0004_Load(BGSLoadFormBuffer* apLoadGameBuffer)
{
    unsigned int inavmeshID;

    inavmeshID = 0;
    apLoadGameBuffer->ReadFormIdentifier(static_cast<void*>(&inavmeshID));

    ((NavMeshInfo**)((char*)this + 0x10))[0] =
        ((NavMeshLookupView_00693d70*)((TES*)g_TES)->GetActiveCell(inavmeshID))->FindReferenceByFormId();

    {
        unsigned int isaveGameCount;

        isaveGameCount = apLoadGameBuffer->ReadElementCount();
        ((BSSimpleArray<FormLoadEntry*>*)this)->SetSize(isaveGameCount, true);

        {
            unsigned int i;

            for (i = 0; i < isaveGameCount; ++i)
            {
                FormLoadEntry** ppFormLoadEntry;

                ppFormLoadEntry = &((BSSimpleArray<FormLoadEntry*>*)this)->GetAt((int)i);
                *ppFormLoadEntry = (FormLoadEntry*)new FUN_006e0190();

                (*ppFormLoadEntry)->LoadForm(apLoadGameBuffer);
                ((TESConditionItem*)*ppFormLoadEntry)->SetObjectType((int)((NavMeshInfo**)((char*)this + 0x10))[0]);
            }
        }
    }
}

// @fnv 0x006e02a0
// pdb: PathingLOSGridMap::~PathingLOSGridMap | PathingLOSGridMap.obj | retail, upstream name already matches, high
PathingLOSGridMap::~PathingLOSGridMap()
{
    ClearMap();
}
