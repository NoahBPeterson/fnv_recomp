#pragma once

#include "BGSTerrainChunkLoadTask.h"
#include "NiLayoutCheck.h"

class BGSTerrainNode;
class BSShaderProperty;

// PC 006FA210 / 006FA990. The task reference counts queued work, not NiObjects.
class BGSTerrainChunk
{
public:
    BGSTerrainChunk(BGSTerrainNode* node, int level, short x, short y);
    void OnLoadFinished();
    void Prepare();
    void AddSelfToList();
    void RemoveFromTerrainChunksList();
    void Hide();
    void Show();
    static void ShowMinimumDetail();
    static void ShowNormalDetail();
    static void EnableLODWaterProcessing(bool enable);
    int BGSTerrainChunk_GetTexture(int type);

    BGSTerrainNode* owner;
    NiPointer<NiAVObject> terrain, water, reflectiveWater, root;
    NiPointer<NiAVObject> extra14, extra18;
    unsigned int state1C, state20;
    NiPointer<BGSTerrainChunkLoadTask> queued;
    bool loaded, attached, prepared;
    NiPointer<BSShaderProperty> shader;
};

FNV_NI_LAYOUT_CHECK(TerrainChunk_queued, offsetof(BGSTerrainChunk, queued), 0x24, 0x40);
FNV_NI_LAYOUT_CHECK(TerrainChunk_loaded, offsetof(BGSTerrainChunk, loaded), 0x28, 0x48);
FNV_NI_LAYOUT_CHECK(TerrainChunk_prepared, offsetof(BGSTerrainChunk, prepared), 0x2a, 0x4a);
FNV_NI_LAYOUT_CHECK(TerrainChunk_shader, offsetof(BGSTerrainChunk, shader), 0x2c, 0x50);
FNV_NI_LAYOUT_CHECK(TerrainChunk_size, sizeof(BGSTerrainChunk), 0x30, 0x58);
