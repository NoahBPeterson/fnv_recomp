#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../include/BGSTerrainChunkLoadTask.h"
#include "../../../include/AutoMemContext.h"
#include "../../../include/MEM_CONTEXT.h"
#include "../../../include/BSStream.h"
#include "../../../include/BSSegmentedTriShape.h"
#include "../../../include/NiNode.h"
#include "fnv_setting_globals.h"

// PC 006FBD00 uses occupied count to gate each water child, but indexes
// the original slots. Separate top-level objects do not use the water gates.
static void RetainTerrainObjects(NiStream& stream, BGSTerrainChunkLoadTask& task)
{
    NiAVObject* object = stream.GetObjectAt(0);
    if (NiNode* node = object->IsSceneNode())
    {
        task.root = object;
        task.terrain = node->GetAt(0u);
        if (node->NiNode_GetChildCount() > 1 && g_011c7adc.GetBoolValue())
        {
            task.water = node->GetAt(1u)->IsGeometry();
            if (BSSegmentedTriShape* shape = task.water->IsSegmentedTriShape())
                if (shape->GetSegmentCount() == 3)
                    task.water = nullptr;
        }
        if (node->NiNode_GetChildCount() > 2 && g_011c7adc.GetBoolValue())
            task.reflectiveWater = node->GetAt(2u)->IsGeometry();
    }
    else
    {
        task.terrain = object;
        if (stream.GetObjectCount() > 1)
            task.water = stream.GetObjectAt(1);
    }
}

// @fnv 0x006fbd00
void BGSTerrainChunkLoadTask::Run()
{
    AutoMemContext context(MEM_CONTEXT_MEM_CONTEXT_LODLANDSCAPE, true,
        "D:\\_Fallout3\\Platforms\\Common\\Code\\Fallout Shared\\Distant Terrain System\\BGSTerrainChunk.cpp", 0x298);
    BSFile* file = GetFile(0, 1);
    BSStream stream;
    if (stream.BSStream_Load(GetFileName(), file))
        RetainTerrainObjects(stream, *this);
}
