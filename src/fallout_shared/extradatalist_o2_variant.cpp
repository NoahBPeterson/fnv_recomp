// This variant's only PC function is the shadow-scene light lookup.
// Keep its original unit in the manifest; the queue and its lock belong to ShadowSceneNode.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiRefObject_inline.h"
#include "NiTListItem.h"
#include "ShadowSceneNode.h"
#include "ShadowSceneLight.h"

static_assert(sizeof(void*) != 4 || (offsetof(ShadowSceneNode, lLightList) == 0xb4 &&
              offsetof(ShadowSceneNode, bAllowLightRemoveQueues) == 0x1fc &&
              offsetof(ShadowSceneLight, spLight) == 0xf8), "Win32 shadow light lookup");

// @fnv 0x00b5eed0
void ShadowSceneNode::RemoveLight(NiLight* light)
{
    if (!light || !bAllowLightRemoveQueues)
        return;
    for (auto* item = lLightList.m_pkHead; item; item = item->m_pkNext)
    {
        ShadowSceneLight* sceneLight = item->m_element.m_pObject;
        if (sceneLight && sceneLight->spLight.m_pObject == light)
        {
            const NiPointer<ShadowSceneLight> keepAlive(sceneLight);
            QueueLightRemoval(keepAlive);
            return;
        }
    }
}
