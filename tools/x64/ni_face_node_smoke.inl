// The face node has several unrelated virtual callbacks not yet part of Scene.
// Trap them rather than replacing any of the clone, controller or ownership paths.
#include "BSFaceGenNiNode.h"
#include "BSFaceGenAnimationData.h"
#include "facegen_clone_bodies.inl"
const NiRTTI* BSFaceGenNiNode::GetRTTI() const { std::abort(); }
void BSFaceGenNiNode::Unk_108() { std::abort(); }
void BSFaceGenNiNode::Unk_10C() { std::abort(); }
void BSFaceGenNiNode::Unk_110() { std::abort(); }
void BSFaceGenNiNode::Unk_118() { std::abort(); }
void BSFaceGenNiNode::vf72() { std::abort(); }
void BSFaceGenNiNode::vf73() { std::abort(); }
void BSFaceGenNiNode::vf74() { std::abort(); }

namespace {
void checkFaceNodeClone()
{
    const unsigned before = NiRefObject::ms_lObjectCount;
    // Pin a test animation record: the clone only touches its NiRefObject header.
    alignas(BSFaceGenAnimationData) unsigned char bytes[sizeof(BSFaceGenAnimationData)]{};
    auto* animation = reinterpret_cast<BSFaceGenAnimationData*>(bytes);
    animation->IncRefCount();
    {
        TestContext context;
        BSFaceGenNiNode source;
        const float identity[3][3]{{1,0,0},{0,1,0},{0,0,1}};
        assert(!std::memcmp(&source.rotation, identity, sizeof(identity)));
        assert(source.bAnimationUpdate && !source.bApplyRotationToParent && !source.owner);
        assert(!source.unkD4 && !source.unkD5 && source.unkD7 && source.unkDC == -1.0f);
        source.rotation.m_pEntry[1][2] = 7.0f;
        source.unkD4 = source.unkD5 = true;
        source.unkD7 = false;
        source.unkDC = 0.75f;
        source.unkE0 = source.unkE1 = true;
        source.unkE2 = source.unkEC = true;
        source.owner = &source;
        source.SetApplyRotToParent(true);
        source.SetAnimationUpdate(false);
        source.SetAnimationData(animation);
        assert(animation->GetRefCount() == 2);
        NiObject* base = &source;
        NiPointer<NiObject> copy(base->MakeClone(context));
        auto* target = static_cast<BSFaceGenNiNode*>(copy.m_pObject);
        assert(target != &source && target->GetAnimationData() == animation && animation->GetRefCount() == 3);
        assert(!std::memcmp(&target->rotation, &source.rotation, sizeof(source.rotation)));
        assert(target->unkD4 && target->unkD5 && !target->bAnimationUpdate && !target->unkD7);
        assert(target->unkDC == 0.75f && target->unkE0 && target->unkE1);
        assert(!target->bApplyRotationToParent && !target->unkE2 && !target->owner && !target->unkEC);
        NiObject* found = nullptr;
        assert(NiObject::LookupClone(&source, context, found) && found == target);
        assert(NiObject::HasProcessedClone(&source, context));
        assert(!NiObject::HasProcessedClone(target, context));
        copy = nullptr;
        assert(animation->GetRefCount() == 2);
    }
    assert(animation->GetRefCount() == 1 && NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 face node: clone-map target, source processing, copied fields and animation ownership passed");
}
}
