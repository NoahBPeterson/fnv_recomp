#pragma once

#include "BGSDistantObjectBlockLoadTask.h"
#include "BGSTerrainNode.h"
#include "BGSTerrainManager.h"

// PC 006F6150 updates the two task slots independently. The owner and manager
// are borrowed; the two batches of geometry and the pending tasks are retained.
class BGSDistantObjectBlock
{
public:
    BGSTerrainNode* owner;
    NiPointer<NiAVObject> mesh, node, previousMesh;
    NiPointer<NiAVObject> stinger, previousStinger;
    NiPointer<BGSDistantObjectBlockLoadTask> primaryTask, stingerTask;
    bool completed;
    bool flag21;
    bool flag22;
    bool highPriority;
    bool highPriorityFailed;
    unsigned char padding25[3];
    unsigned int unk28;

    NiAVObject* GetNode(bool stingerVersion);
    NiAVObject* GetMesh(bool stingerVersion);
    static void EnableStingerRenderAll(NiAVObject* object, bool show);
    void UpdateStingerVisibility(NiAVObject* object, int level, unsigned short x, unsigned short y);
    void EnableAllStingerVisibility(NiAVObject* object);
    void AddSelfToGlobalList();
    void RemoveFromGlobalList();
    bool IsInGlobalList();
    void Attach();
    void Detach();
    void Prepare();
    void PrepareStingerObject(NiAVObject* object);
    static void ResetCullResults();

    bool IsHighPriority() const;
    void MarkHighPriorityFailed();
    void UpdateReferences(bool update);
};
