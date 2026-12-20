// Exercise the same list operations and visibility decisions as both
// water render passes. Only the world/renderer-owned receivers are inputs.
#include "BSSimpleList.h"
#include <unordered_map>
struct BGSMusicType;
class NativeWorldReferenceIndex;

struct VisibilityManager
{
    unsigned iMinLevel = 4;
    bool bHasLOD = false;
    static bool GetCurrentWorldHasLOD();
    static void DisableBlockVisibility();
    static void EnableBlockVisibility();
    unsigned GetMinLevel();
    static void ShowMinimumDetail();
    static void ShowNormalDetail();
};
struct VisibilityWorld
{
    enum PARENT_USE_FLAG { PU_LOD = 1 };
    VisibilityManager* terrain = nullptr;
    VisibilityWorld* pParentWorld = nullptr;
    unsigned short sParentUseFlags = 0;
    float fLODWaterHeight = 0;
    bool GetParentUseFlag(PARENT_USE_FLAG);
    VisibilityWorld* GetParentWorld(PARENT_USE_FLAG);
    VisibilityManager* GetWorldTerrainManager();
};
static struct { VisibilityWorld* pWorldSpace = nullptr; } visibilityTES;
struct VisibilityNode;
class VisibilityChunk
{
public:
    VisibilityNode* owner = nullptr;
    bool loaded = false, attached = false;
    NiPointer<NiAVObject> terrain, water, reflectiveWater, root;
    void AddSelfToList();
    void RemoveFromTerrainChunksList();
    void Hide();
    void Show();
    static void ShowMinimumDetail();
    static void ShowNormalDetail();
};
struct VisibilityNode
{
    VisibilityManager* pManager = nullptr;
    VisibilityChunk* pChunk = nullptr;
    unsigned iLevel = 4;
    short m_sX = 0, m_sY = 0;
    bool m_bPersistent = false, m_bNodeInitialized = false;
    VisibilityNode* pChildren[4]{};
    bool IsPersistent() const;
    bool IsSplit() const;
    bool BGSTerrainNode_CheckMeshSolid(bool);
    bool BGSTerrainNode_CheckMeshSolidUnderMe(bool);
};
extern BSSimpleList<VisibilityChunk*> visibilityChunks;
#include "terrain_visibility_bodies.inl"
BSSimpleList<VisibilityChunk*> visibilityChunks;

static void CheckWaterRecord()
{
    WaterRecordOwner source, copy;
    source.InitializePersistentRefData();
    copy.InitializePersistentRefData();
    assert(source.persistentRefs != copy.persistentRefs);
    assert(!copy.RecordState().parent && !copy.RecordState().musicType);
    auto* music = reinterpret_cast<BGSMusicType*>(&source);
    source.RecordState() = {1, 2, 3, 4, 5, 6, 7, music};
    source.persistentRefs->mobile.push_back(nullptr);
    copy.RecordState() = source.RecordState();
    assert(copy.persistentRefs->mobile.empty());
    source.ClearPersistentRefData();
    assert(source.persistentRefs->mobile.empty() && source.RecordState().music == 6);
    source.RecordState() = {};
    source.DestroyPersistentRefData();
    assert(!source.persistentRefs);
    auto& state = copy.RecordState();
    assert(state.climate == 1 && state.imageSpace == 2 && state.encounterZone == 3);
    assert(state.water == 4 && state.lodWater == 5 && state.music == 6 && state.parent == 7);
    assert(state.musicType == music);
    copy.RecordState() = {};
    assert(!state.climate && !state.parent && !state.musicType);
    copy.DestroyPersistentRefData();
    assert(!copy.persistentRefs);
}

static void CheckWaterWorld()
{
    CheckWaterRecord();
    VisibilityWorld child, parent, top;
    VisibilityManager own, inherited;
    assert(!VisibilityManager::GetCurrentWorldHasLOD());
    visibilityTES.pWorldSpace = &child;
    assert(!VisibilityManager::GetCurrentWorldHasLOD());
    child.terrain = &own;
    child.pParentWorld = &parent;
    child.fLODWaterHeight = -16.25f;
    parent.fLODWaterHeight = 88.5f;
    parent.terrain = &inherited;
    own.bHasLOD = true;
    for (unsigned flags = 0; flags < 64; ++flags)
    {
        child.sParentUseFlags = static_cast<unsigned short>(flags);
        assert(VisibilityManager::GetCurrentWorldHasLOD() == !(flags & 2));
        assert(CurrentLODWaterHeight() == -16.25f);
    }
    parent.pParentWorld = &top;
    parent.sParentUseFlags = 2;
    assert(!VisibilityManager::GetCurrentWorldHasLOD());
    top.terrain = &own;
    assert(VisibilityManager::GetCurrentWorldHasLOD());
    assert(CurrentLODWaterHeight() == -16.25f);
    visibilityTES.pWorldSpace = nullptr;
    assert(!visibilityDisabled);
    for (int i = 0; i < 2; ++i)
    {
        VisibilityManager::DisableBlockVisibility();
        assert(visibilityDisabled == 1);
        VisibilityManager::EnableBlockVisibility();
        assert(visibilityDisabled == 0);
    }
}

static void CheckTerrainVisibility()
{
    CheckWaterWorld();
    VisibilityManager manager;
    VisibilityNode parent, other, nodes[4];
    VisibilityChunk chunk, transient, children[4];
    parent.pManager = &manager;
    parent.iLevel = 8;
    parent.m_bPersistent = parent.m_bNodeInitialized = true;
    chunk.owner = &parent;
    transient.owner = &other;
    for (unsigned i = 0; i < 4; ++i)
    {
        nodes[i].pManager = &manager;
        nodes[i].pChunk = &children[i];
        parent.pChildren[i] = &nodes[i];
        children[i].loaded = (i % 2 == 0);
        children[i].attached = !children[i].loaded;
    }
    for (bool loadedOnly : {false, true})
    {
        assert(parent.BGSTerrainNode_CheckMeshSolidUnderMe(loadedOnly));
        for (auto& node : nodes)
        {
            auto* saved = node.pChunk;
            node.pChunk = nullptr;
            assert(!parent.BGSTerrainNode_CheckMeshSolidUnderMe(loadedOnly));
            node.pChunk = saved;
        }
    }
    children[1].attached = false;
    for (int x : {-41, -40, 0, 40, 41})
        for (int y : {-45, -44, 0, 44, 45})
        {
            parent.m_sX = static_cast<short>(x);
            parent.m_sY = static_cast<short>(y);
            assert(parent.BGSTerrainNode_CheckMeshSolidUnderMe(false) == (std::abs(x) > 40 || std::abs(y) > 44));
        }
    parent.iLevel = manager.iMinLevel;
    assert(!parent.BGSTerrainNode_CheckMeshSolidUnderMe(true));
    parent.iLevel = 8;
    parent.m_sX = parent.m_sY = 0;
    children[1].attached = true;

    chunk.terrain = new NiCamera;
    chunk.water = new NiCamera;
    chunk.reflectiveWater = new NiCamera;
    chunk.root = new NiNode(0);
    transient.terrain = new NiCamera;
    const unsigned mask = 0x2000;
    for (auto* object : {chunk.terrain.m_pObject, chunk.water.m_pObject, chunk.reflectiveWater.m_pObject,
                         chunk.root.m_pObject, transient.terrain.m_pObject})
        object->m_uFlags = mask;
    auto expect = [&](bool hidden, bool otherHidden) {
        assert(chunk.root->m_uFlags == mask);
        assert(chunk.terrain->m_uFlags == (mask | hidden));
        assert(chunk.water->m_uFlags == (mask | hidden));
        assert(chunk.reflectiveWater->m_uFlags == (mask | hidden));
        assert(transient.terrain->m_uFlags == (mask | otherHidden));
    };
    assert(visibilityChunks.IsEmpty());
    chunk.AddSelfToList();
    transient.AddSelfToList();
    VisibilityManager::ShowNormalDetail();
    expect(true, false);
    VisibilityManager::ShowMinimumDetail();
    expect(false, true);
    parent.m_bNodeInitialized = false;
    VisibilityManager::ShowNormalDetail();
    expect(false, false);
    parent.m_bNodeInitialized = true;
    children[1].attached = false;
    VisibilityManager::ShowNormalDetail();
    expect(false, false);
    chunk.AddSelfToList();
    assert(visibilityChunks.GetNext()->GetNext()->GetItem() == &chunk);
    chunk.RemoveFromTerrainChunksList();
    assert(visibilityChunks.GetItem() == &transient && visibilityChunks.GetNext()->GetItem() == &chunk);
    chunk.RemoveFromTerrainChunksList();
    assert(!visibilityChunks.GetNext() && visibilityChunks.GetItem() == &transient);
    chunk.RemoveFromTerrainChunksList();
    transient.RemoveFromTerrainChunksList();
    assert(visibilityChunks.IsEmpty());
    std::puts("Win32 terrain visibility: four children, signed boundaries, detail modes, flags and list ownership passed.");
}
