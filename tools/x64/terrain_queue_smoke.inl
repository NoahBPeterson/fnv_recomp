// Use real queued-file, scene, settings and ownership code. The fixture
// supplies the task's input and observes the final dirty flag without a
// world, file dispatch, terrain manager or renderer.
#include "BGSTerrainChunk.h"
#include "BGSTerrainManager.h"
#include "BGSTerrainRoots.h"
#include "BSSegmentedTriShape.h"
#include "fnv_setting_globals.h"

struct TerrainResult;
struct TerrainRequest : QueuedFileEntry
{
    explicit TerrainRequest(TerrainResult* target) : QueuedFileEntry(3), owner(target) {}
    TerrainResult* owner;
    int iX = -8, iY = 12, iLevel = 4;
    NiPointer<NiAVObject> terrain, water, reflectiveWater, root;
    bool bCanceled = false;
    void CopyTerrain(NiPointer<NiAVObject>&) const;
    void CopyReflection(NiPointer<NiAVObject>&) const;
    void CopyRoot(NiPointer<NiAVObject>&) const;
    void Finish() override;
};

struct TerrainResult
{
    struct Manager { bool bNeedsImmediateUpdate = false; } manager;
    struct Parent { Manager* pManager; } parent{&manager};
    Parent* owner = &parent;
    NiPointer<NiAVObject> terrain, water, reflectiveWater, root;
    NiPointer<TerrainRequest> queued;
    bool loaded = false;
    void OnLoadFinished();
};

// The PC root readers are instance methods but don't access this.
struct TerrainRootReader
{
    NiNode* GetTreeNode();
    NiNode* GetLODLandRoot();
    NiNode* GetLODObjectRoot();
};

#include "terrain_queue_bodies.inl"

static void CheckTerrainRoots()
{
    TerrainRootReader roots;
    for (int cycle = 0; cycle < 2; ++cycle)
    {
        NiPointer<NiNode> parent(new NiNode(0)), other(new NiNode(0)), tree(new NiNode(0));
        EnsureTerrainRoots(nullptr);
        assert(!roots.GetLODLandRoot() && !roots.GetLODObjectRoot() && !roots.GetTreeNode());
        BGSTerrainManager::SetTreeNode(tree.m_pObject);
        BGSTerrainManager::SetTreeNode(tree.m_pObject);
        assert(roots.GetTreeNode() == tree.m_pObject && tree->GetRefCount() == 2);
        EnsureTerrainRoots(parent.m_pObject);
        auto* land = roots.GetLODLandRoot();
        auto* objects = roots.GetLODObjectRoot();
        assert(land && objects && land != objects);
        assert(land->m_pkParent == parent.m_pObject && objects->m_pkParent == parent.m_pObject);
        assert(land->GetRefCount() == 2 && objects->GetRefCount() == 2);
        EnsureTerrainRoots(parent.m_pObject);
        EnsureTerrainRoots(other.m_pObject);
        assert(parent->m_kChildren.m_usSize == 2 && other->m_kChildren.m_usSize == 0);
        assert(parent->GetAt(0) == land && parent->GetAt(1) == objects);
        assert(land == roots.GetLODLandRoot() && objects == roots.GetLODObjectRoot());
        BGSTerrainManager::DeallocateStaticNodes();
        BGSTerrainManager::DeallocateStaticNodes();
        assert(!roots.GetLODLandRoot() && !roots.GetLODObjectRoot() && !roots.GetTreeNode());
        assert(land->GetRefCount() == 1 && objects->GetRefCount() == 1 && tree->GetRefCount() == 1);
    }
}

static void CheckTerrainObjects()
{
    CheckTerrainRoots();
    const bool waterEnabled = g_011c7adc.GetBoolValue();
    NiPointer<NiAVObject> mesh(new NiCamera), water(new NiCamera), refl(new NiCamera);
    g_011c7adc.uValue.b = false;
    {
        TerrainResult result;
        NiPointer<TerrainRequest> task(new TerrainRequest(&result));
        result.queued = task;
        task->Finish();
        assert(!result.loaded && result.queued.m_pObject && !result.manager.bNeedsImmediateUpdate);
        {
            NiStream stream;
            stream.InsertObject(mesh.m_pObject);
            stream.InsertObject(water.m_pObject);
            RetainTerrainObjects(stream, *task.m_pObject);
        }
        assert(!task->root.m_pObject && task->terrain.m_pObject == mesh.m_pObject);
        assert(task->water.m_pObject == water.m_pObject && !task->reflectiveWater.m_pObject);
        task->reflectiveWater = refl;
        task->Finish();
        assert(result.loaded && !result.queued.m_pObject && result.manager.bNeedsImmediateUpdate);
        task = nullptr;
        assert(!result.root.m_pObject && result.terrain.m_pObject == mesh.m_pObject);
        assert(result.water.m_pObject == water.m_pObject && result.reflectiveWater.m_pObject == refl.m_pObject);
        assert(!std::strcmp(mesh->m_kName.m_kHandle, "Terrain LOD | Level 4 | Cells (-8,12)-(-5,15)"));
        assert(!std::strcmp(water->m_kName.m_kHandle, "Water LOD | Level 4 | Cells (-8,12)-(-5,15)"));
        assert(!std::strcmp(refl->m_kName.m_kHandle, "Water LOD w/ refl.) | Level 4 | Cells (-8,12)-(-5,15)"));
    }
    assert(mesh->GetRefCount() == 1 && water->GetRefCount() == 1 && refl->GetRefCount() == 1);
    for (bool cancel : {false, true})
    {
        TerrainResult result;
        NiPointer<TerrainRequest> task(new TerrainRequest(&result));
        result.queued = task;
        auto* root = new NiNode(4);
        {
            NiStream stream;
            root->AttachChildInAvailableSlot(mesh.m_pObject, true);
            if (cancel)
            {
                root->AttachChildInAvailableSlot(water.m_pObject, true);
                root->AttachChildInAvailableSlot(refl.m_pObject, true);
            }
            g_011c7adc.uValue.b = !cancel;
            stream.InsertObject(root);
            RetainTerrainObjects(stream, *task.m_pObject);
        }
        assert(task->root.m_pObject == root && task->terrain.m_pObject == mesh.m_pObject);
        assert(!task->water.m_pObject && !task->reflectiveWater.m_pObject);
        task->bCanceled = cancel;
        if (cancel)
        {
            task->water = water;
            task->reflectiveWater = refl;
        }
        task->Finish();
        assert(result.loaded != cancel && result.manager.bNeedsImmediateUpdate != cancel);
        assert(task->root.m_pObject == root && bool(result.queued.m_pObject) == cancel);
        if (cancel)
            assert(!task->terrain.m_pObject && !task->water.m_pObject && !task->reflectiveWater.m_pObject);
        else
            assert(result.root.m_pObject == root && result.terrain.m_pObject == mesh.m_pObject);
    }
    assert(mesh->GetRefCount() == 1 && water->GetRefCount() == 1 && refl->GetRefCount() == 1);
    g_011c7adc.uValue.b = waterEnabled;
    std::puts("Win32 terrain: roots, water gates, names, publication and cancellation passed.");
}
