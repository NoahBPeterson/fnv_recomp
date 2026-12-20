#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiBSBoneLODController.h"
#include "../../../../include/NiStream.h"
#include "fnv_native_allocator.h"
#include "fnv_native_stream_bytes.h"

// NiBSBoneLODController allocates the groups on the game heap. The two
// pointer buffers use the Ni allocator and hold non-owning links.
void* LinkSet::operator new(size_t bytes)
{
    return MemoryManager::GetSingleton().Allocate(static_cast<unsigned>(bytes));
}

void LinkSet::operator delete(void* memory) noexcept
{
    MemoryManager::GetSingleton().Deallocate(memory);
}

LinkSet::~LinkSet()
{
    _NiFree_00aa10f0(data);
}

void LinkSet::Append(NiObject* bone)
{
    if (count == capacity)
    {
        const unsigned next = count ? count * 2 : 1;
        auto** buffer = static_cast<NiObject**>(_NiMalloc_00aa1070(next * sizeof(*data)));
        for (unsigned i = 0; i < count; ++i)
            buffer[i] = data[i];
        _NiFree_00aa10f0(data);
        data = buffer;
        capacity = next;
    }
    data[count++] = bone;
}

NiBSBoneLODController::SubObj::~SubObj()
{
    _NiFree_00aa10f0(data);
}

void NiBSBoneLODController::SubObj::Resize(unsigned n)
{
    if (n == capacity)
        return;
    if (n < high)
    {
        for (unsigned i = n; i < high; ++i)
            if (data[i])
                --used;
        high = static_cast<unsigned short>(n);
    }
    capacity = static_cast<unsigned short>(n);
    auto** next = n ? static_cast<LinkSet**>(_NiMalloc_00aa1070(capacity * sizeof(*data))) : nullptr;
    for (unsigned i = 0; i < high; ++i)
        next[i] = data[i];
    for (unsigned i = high; i < capacity; ++i)
        next[i] = nullptr;
    _NiFree_00aa10f0(data);
    data = next;
}

void NiBSBoneLODController::SubObj::SetAt(unsigned index, LinkSet* group)
{
    if (index >= high)
        high = static_cast<unsigned short>(index + 1);
    if (data[index] && !group)
        --used;
    else if (!data[index] && group)
        ++used;
    data[index] = group;
}

void NiBSBoneLODController::SubObj::SetAtGrow(unsigned index, LinkSet* group)
{
    if (index >= capacity)
        Resize(index + grow);
    SetAt(index, group);
}

// @fnv 0x00c53d70
NiBSBoneLODController::NiBSBoneLODController() : m_iLOD(-1), m_uiNumLODs(0)
{}

// @fnv 0x00c53e40
NiBSBoneLODController::~NiBSBoneLODController()
{
    CleanUp();
}

class CloningProcess
{
};
class CloneableObj
{
  public:
    char _pad[0x34];
    int m34;
    int m38;
    void FUN_00a6cfe0(NiBSBoneLODController*, CloningProcess*);
    void NiBSBoneLODController_CopyMembers(NiBSBoneLODController*, CloningProcess*);
};

extern MemoryManager DAT_011f6238;
void* _NiMalloc_00aa1070(unsigned int n);
struct ArrW
{
    void** m_pBase;
    unsigned int m_uiMax;
    unsigned int m_uiSize;
    static void* operator new(unsigned int n)
    {
        int aiD[2];
        return DAT_011f6238.Game_DoHeapAlloc(n);
    }
    ArrW(unsigned int uiMax = 0)
    {
        if (uiMax > 0)
            m_pBase = (void**)_NiMalloc_00aa1070(sizeof(void*) * uiMax);
        else
            m_pBase = 0;
        m_uiMax = 0;
        m_uiSize = 0;
    }
    unsigned int GetSize()
    {
        unsigned int n = m_uiSize;
        int aiD[14];
        return n;
    }
    void AppendLinkID(void* const& p);
};
struct TArrW
{
    void* m0;
    void* m4;
    unsigned short m_us8;
    unsigned short m_usA;
    unsigned short m_usC;
    unsigned short m_usGrow;
    void FUN_00a90180(unsigned int n);
    void FUN_00ba3aa0(unsigned int i, ArrW* const& p);
    void SetAtGrow(unsigned int i, ArrW* const& p)
    {
        if (i >= m_us8)
            FUN_00a90180(i + m_usGrow);
        FUN_00ba3aa0(i, p);
    }
};
struct TargetW
{
    char pad[0x34];
    int m_i34;
    char pad2[0x3c - 0x38];
    TArrW m_kArr;
};
struct ObjW;
struct MapW
{
    bool FUN_00a53c30(void* k, void* pv);
};
struct StreamW
{
    MapW* m_pTaskMap;
};
class SelfW
{
  public:
    char pad[0x40];
    ArrW** m_ppkArr;
    unsigned short m44;
    unsigned short m_usElementCount;
    void FUN_00a6d0c0(StreamW* p);
    void NiBSBoneLODController_ProcessClone(StreamW* arCloneData);
};
// @fnv 0x00c53430
// src: XBOX_PDB 0x00c53430
// pdb: NiBSBoneLODController::ProcessClone | NiBSBoneLODController.obj | retail, upstream name already matches, high
// pdb params: arCloneData
// pdb locals: pkDest, ui, bSuccess, iLOD, pkOldSet, pkNewSet, uj, pkOldBone, bCloned, pkNewBone
void SelfW::NiBSBoneLODController_ProcessClone(StreamW* arCloneData)
{
    int iSaved;
    {
        unsigned int i;
        FUN_00a6d0c0(arCloneData);
        {
            TargetW* pkTarget = 0;
            arCloneData->m_pTaskMap->FUN_00a53c30(this, &pkTarget);
            for (i = 0; i < m_usElementCount; i++)
            {
                ArrW* pkSrc = m_ppkArr[i];
                if (pkSrc)
                {
                    ArrW* pkNew = new ArrW;
                    pkTarget->m_kArr.SetAtGrow(i, pkNew);
                    for (unsigned int j = 0; j < pkSrc->GetSize(); j++)
                    {
                        void* pkObj = pkSrc->m_pBase[j];
                        if (pkObj)
                        {
                            void* pkLinked = 0;
                            bool bFound = arCloneData->m_pTaskMap->FUN_00a53c30(pkObj, &pkLinked);
                            if (bFound)
                                pkNew->AppendLinkID(pkLinked);
                            else
                                pkNew->AppendLinkID(0);
                        }
                        else
                        {
                            pkNew->AppendLinkID(0);
                        }
                    }
                }
                else
                {
                    pkTarget->m_kArr.SetAtGrow(i, 0);
                }
            }
            auto* controller = reinterpret_cast<NiBSBoneLODController*>(pkTarget);
            iSaved = controller->GetBoneLOD();
            controller->m_iLOD = -1;
            controller->SetBoneLOD(iSaved);
        }
    }
}

// @fnv 0x00c53af0
bool NiBSBoneLODController::IsEqual(NiObject* object) const
{
    if (!NiTimeController::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiBSBoneLODController*>(object);
    if (m_iLOD != other->m_iLOD || m_uiNumLODs != other->m_uiNumLODs ||
        m_kBoneArray.high != other->m_kBoneArray.high)
        return false;
    for (unsigned i = 0; i < m_kBoneArray.high; ++i)
    {
        const auto* a = m_kBoneArray.data[i];
        const auto* b = other->m_kBoneArray.data[i];
        if (!a || !b)
        {
            if (a != b)
                return false;
            continue;
        }
        if (a->count != b->count)
            return false;
        for (unsigned j = 0; j < a->count; ++j)
            if (!a->data[j]->IsEqual(b->data[j]))
                return false;
    }
    return true;
}

// @fnv 0x00c53870
void NiBSBoneLODController::LoadBinary(NiStream& stream)
{
    NiTimeController::LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_iLOD);
    FnvStartup::ReadStreamValue(stream, m_uiNumLODs);
    unsigned groups = 0;
    FnvStartup::ReadStreamValue(stream, groups);
    for (unsigned i = 0; i < groups; ++i)
    {
        // Even a zero-length group has an entry. LinkObject replaces the
        // temporary controller pointers after all the bones have loaded.
        auto* group = new LinkSet;
        m_kBoneArray.SetAtGrow(i, group);
        unsigned bones = 0;
        FnvStartup::ReadStreamValue(stream, bones);
        for (unsigned j = 0; j < bones; ++j)
        {
            group->Append(this);
            stream.ReadLinkID();
        }
    }
}

namespace fnv_00c53360 {
struct Allocator_c53360
{
    virtual void slot0();
    virtual void* Allocate(unsigned int& size, unsigned int& alignment, int eventType, bool accurate, const char* file,
                           int line, const char* function);
};
struct Manager_c53360
{
    Allocator_c53360* allocator;
};
extern Manager_c53360* DAT_011f6080;
class FUN_00c53d70 : public NiBSBoneLODController
{
  public:
    // NiMemObject::operator new (0x00aa13e0) as an inline-declared body: 0x00c53360 calls it out of line but its
    // frame keeps the slots of the inline candidate's two locals.
    static void* operator new(unsigned int size)
    {
        unsigned int requested = size ? size : 1;
        unsigned int alignment = 4;
        return DAT_011f6080->allocator->Allocate(requested, alignment, 1, true, 0, -1, 0);
    }
    FUN_00c53d70();
};
class CloneOwner_c53360 : public CloneableObj
{
  public:
    NiBSBoneLODController* NiBSBoneLODController_CreateClone(CloningProcess* arCloneData);
};
// @fnv 0x00c53360
// src: XBOX_PDB 0x00c53360
// pdb: NiBSBoneLODController::CreateClone | NiBSBoneLODController.obj | retail, upstream name already matches, high
// pdb params: arCloneData
// pdb locals: pkCtlr
NiBSBoneLODController* CloneOwner_c53360::NiBSBoneLODController_CreateClone(CloningProcess* arCloneData)
{
    NiBSBoneLODController* result = new FUN_00c53d70;
    this->NiBSBoneLODController_CopyMembers(result, arCloneData);
    return result;
}
}  // namespace fnv_00c53360

namespace fnv_00c537f0 {
void* __cdecl Object_DispatchCommandFour(unsigned int size);
struct FUN_00c53d70
{
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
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
    static void* operator new(unsigned int size)
    {
        int unused[2];
        (void)unused;
        return Object_DispatchCommandFour(size);
    }
    FUN_00c53d70();
};
// @fnv 0x00c537f0
// src: EXE 0x00c537f0
// pdb: NiBSBoneLODController::CreateObject | NiBSBoneLODController.obj | retail, upstream name already matches, high
FUN_00c53d70* __cdecl NiBSBoneLODController_CreateObject()
{
    return new FUN_00c53d70;
}
}  // namespace fnv_00c537f0
