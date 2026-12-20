// Test-only culler. The scene methods come from fnv_native_scene_updates.inl.
#include "NiCullingProcess.h"
#include "NiNode.h"
#include <cassert>
#include <cstdlib>
#include <vector>

NiCullingProcess::NiCullingProcess(NiVisibleArray* visible)
    : m_bUseVirtualAppend(false), m_pkVisibleSet(visible), m_pkCamera(nullptr),
      m_kFrustum{}, m_kPlanes{}
{}

#define UNTESTED_CULL_SLOT(method) method { std::abort(); }
UNTESTED_CULL_SLOT(void* NiCullingProcess::GetRTTI())
UNTESTED_CULL_SLOT(void NiCullingProcess::vfn_40())
UNTESTED_CULL_SLOT(void NiCullingProcess::Process(NiAVObject*))
UNTESTED_CULL_SLOT(void NiCullingProcess::Slot18())
UNTESTED_CULL_SLOT(void NiCullingProcess::Append(NiGeometry*))
#undef UNTESTED_CULL_SLOT

namespace {
struct RecordingCuller final : NiCullingProcess
{
    RecordingCuller() : NiCullingProcess(nullptr) {}
    std::vector<NiAVObject*> visits;

    // Stand in for the frustum decision only. Dispatch back through the
    // object's virtual OnVisible so a mistaken call to Cull re-enters us.
    void Process(NiAVObject* object) override
    {
        assert(object && visits.size() < 4);
        visits.push_back(object);
        object->OnVisible(*this);
    }
};

void checkSceneCulling()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        RecordingCuller culler;
        const NiCullingProcess& types = culler;
        assert(types.IsSceneNode() == nullptr);
        assert(types.IsFadeNode() == nullptr);
        assert(types.IsMultiBoundNode() == nullptr);
        assert(types.IsGeometry() == nullptr);
        assert(types.IsTriBasedGeometry() == nullptr);
        assert(types.IsTriStrips() == nullptr);
        assert(types.IsTriShape() == nullptr);
        assert(types.IsSegmentedTriShape() == nullptr);
        assert(types.IsResizableTriShape() == nullptr);
        assert(types.IsParticlesGeom() == nullptr);
        assert(types.IsLineGeometry() == nullptr);
        assert(types.IsBhkNiCollisionObject() == nullptr);
        assert(types.IsBhkBlendCollisionObject() == nullptr);
        assert(types.IsBhkRigidBody() == nullptr);
        assert(types.IsBhkLimitedHingeConstraint() == nullptr);
        NiPointer<NiNode> root(new NiNode(4));
        NiPointer<NiAVObject> first(new NiAVObject);
        NiPointer<NiAVObject> hidden(new NiAVObject);
        NiPointer<NiAVObject> last(new NiAVObject);
        hidden->m_uFlags |= NiAVObject::APP_CULLED;
        root->AddObjectAt(0, first.m_pObject);
        // Leave slot one empty: traversal uses the slot count, not the live count.
        root->AddObjectAt(2, hidden.m_pObject);
        root->AddObjectAt(3, last.m_pObject);
        assert(root->GetNumChildren() == 4 && !root->GetChildAt(1));

        assert(!root->m_kWorldBound);
        root->OnVisible(culler);
        root->EnsureWorldBound();
        auto* bound = reinterpret_cast<NiBound*>(root->m_kWorldBound);
        assert(bound && bound->m_fRadius == 0.0f);
        root->OnVisible(culler);
        bound->m_fRadius = 1.0f;
        root->NiAVObject::OnVisible(culler);
        assert(culler.visits.empty());

        root->Cull(culler);
        assert((culler.visits == std::vector<NiAVObject*>{
            root.m_pObject, first.m_pObject, last.m_pObject}));
        culler.visits.clear();
        hidden->m_uFlags &= ~NiAVObject::APP_CULLED;
        root->Cull(culler);
        assert((culler.visits == std::vector<NiAVObject*>{
            root.m_pObject, first.m_pObject, hidden.m_pObject, last.m_pObject}));
    }
    assert(NiRefObject::ms_lObjectCount == live);
}
}
