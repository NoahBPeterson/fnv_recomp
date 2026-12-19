#pragma once

#include "NiRect.h"

class BSShaderAccumulator;
class NiCamera;
class NiRTTI;
class NiNode;
class SceneGraph;

extern "C" NiCamera* BSTreeManager_GetCamera();

namespace FnvStartup {

struct MainSceneAccumulators {
    BSShaderAccumulator* entries[5];
    BSShaderAccumulator* operator[](unsigned index) const { return entries[index]; }
};
MainSceneAccumulators GetMainSceneAccumulators(void* main);
void InitializeMainScene(void* main);
SceneGraph* WorldScene() noexcept;
NiNode* WorldCameraRoot();
void SetWorldScene(SceneGraph* scene);
void SetShaderSceneCamera(NiCamera* camera);
void PublishWorldCamera();
inline void SetSceneBits(unsigned int& flags, unsigned int mask, bool enabled)
{
    flags = enabled ? (flags | mask) : (flags & ~mask);
}

constexpr NiRect<float> WorldViewport{0.0f, 1.0f, 1.0f, 0.0f}; // PC 0x011ad840
extern const NiRTTI NiAVObjectRTTI;
extern const NiRTTI NiObjectNETRTTI;
void DestroySceneExtraData(void* data);

}
