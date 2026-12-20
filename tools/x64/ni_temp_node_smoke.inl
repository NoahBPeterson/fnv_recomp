// Compile the real temporary nodes against the standalone Gamebryo scene.
#include "BSTempNode.h"
#include "BSTempNodeManager.h"
#include "temp_node_bodies.inl"

namespace {
void checkNodeAttachment()
{
    struct Tracking final : NiNode {
        Tracking() : NiNode(0) {}
        unsigned byIndex = 0, byObject = 0;
        void AddObjectAt(unsigned, NiAVObject*) override { assert(false && "attach is not insert"); }
        void RemoveObject2(NiAVObject* child, NiAVObject** result) override
        {
            assert(result);
            ++byObject;
            NiNode::RemoveObject2(child, result);
        }
        void RemoveNthObject2(unsigned index, NiAVObject** result) override
        {
            assert(result);
            ++byIndex;
            NiNode::RemoveNthObject2(index, result);
        }
    };

    Tracking first, second;
    NiAVObject* child = new NiNode(0);
    first.AttachChildInAvailableSlot(static_cast<NiAVObject*>(nullptr), true);
    first.AttachChildInAvailableSlot(child, false);
    assert(child->GetRefCount() == 1 && first.GetNumChildren() == 1);
    second.AttachChildInAvailableSlot(child, false);
    assert(!first.GetNumChildren() && first.byObject == 1 && !first.byIndex);
    assert(child->m_pkParent == &second && child->GetRefCount() == 1);
    second.AttachChildInAvailableSlot(new NiNode(0), false);
    NiAVObject* last = new NiNode(0);
    second.AttachChildInAvailableSlot(last, false);
    second.RemoveNthObject(1);
    assert(second.byIndex == 1 && second.GetNumChildren() == 3);
    second.AttachChildInAvailableSlot(last, true);
    assert(second.GetNumChildren() == 2 && second.GetChildAt(1) == last);
    second.AttachChildInAvailableSlot(child, false);
    assert(second.GetNumChildren() == 3 && second.m_kChildren.m_usESize == 2);
    assert(!second.GetChildAt(0) && second.GetChildAt(2) == child);
    assert(second.byObject == 2 && second.byIndex == 1 && child->GetRefCount() == 1);

    NiPointer<NiAVObject> result;
    second.RemoveObject2(last, &result.m_pObject);
    assert(result.m_pObject == last && !last->m_pkParent && last->GetRefCount() == 1);
    auto count = NiRefObject::ms_lObjectCount;
    second.RemoveNthObject2(2, &result.m_pObject);
    assert(result.m_pObject == child && !child->m_pkParent && child->GetRefCount() == 1);
    assert(second.GetNumChildren() == 2 && !second.m_kChildren.m_usESize);
    assert(NiRefObject::ms_lObjectCount == count - 1);
    second.RemoveNthObject2(1, &result.m_pObject);
    assert(!result.m_pObject && second.GetNumChildren() == 2);
    assert(NiRefObject::ms_lObjectCount == count - 2);
    result = new NiNode(0);
    second.RemoveObject2(nullptr, &result.m_pObject);
    assert(!result.m_pObject && NiRefObject::ms_lObjectCount == count - 2);
    result = new NiNode(0);
    second.RemoveNthObject2(99, &result.m_pObject);
    assert(!result.m_pObject && NiRefObject::ms_lObjectCount == count - 2);
    std::puts("Win32 child attachment: cross-parent moves, reattachment, holes and retained outputs passed");
}

void checkNodeSlots()
{
    struct Slots final : NiNode {
        Slots() : NiNode(0) {}
        unsigned replacements = 0;
        void ReplaceNthObject2(unsigned index, NiAVObject* child, NiAVObject** removed) override
        {
            assert(removed);
            ++replacements;
            NiNode::ReplaceNthObject2(index, child, removed);
        }
    };

    Slots node;
    NiPointer<NiAVObject> first(new NiNode(0)), last(new NiNode(0));
    node.AddObjectAt(0, first.m_pObject);
    node.AddObjectAt(2, last.m_pObject);
    node.AddObjectAt(1, nullptr);
    assert(node.GetNumChildren() == 3 && node.m_kChildren.m_usESize == 2);
    auto* inserted = new NiNode(0);
    node.AddObjectAt(0, inserted); // forces growth while retaining a hole
    assert(node.GetChildAt(0) == inserted && node.GetChildAt(1) == first.m_pObject);
    assert(!node.GetChildAt(2) && node.GetChildAt(3) == last.m_pObject);
    assert(node.GetNumChildren() == 4 && node.m_kChildren.m_usESize == 3);
    assert(inserted->GetRefCount() == 1 && last->GetRefCount() == 2);
    node.AddObjectAt(1, inserted); // slot zero becomes empty before shifting
    assert(node.GetNumChildren() == 5 && !node.GetChildAt(0));
    assert(node.GetChildAt(1) == inserted && node.GetChildAt(2) == first.m_pObject);
    assert(!node.GetChildAt(3) && node.GetChildAt(4) == last.m_pObject);
    assert(node.replacements == 0 && inserted->m_pkParent == &node);

    NiPointer<NiAVObject> result;
    node.ReplaceNthObject2(1, inserted, &result.m_pObject);
    assert(result.m_pObject == inserted && inserted->GetRefCount() == 2);
    assert(inserted->m_pkParent == &node && node.GetNumChildren() == 5);
    node.ReplaceNthObject2(1, last.m_pObject, &result.m_pObject);
    assert(result.m_pObject == inserted && !inserted->m_pkParent);
    assert(last->m_pkParent == &node && node.GetChildAt(1) == last.m_pObject);
    assert(node.GetNumChildren() == 4 && node.m_kChildren.m_usESize == 2);
    node.ReplaceNthObject2(7, nullptr, &result.m_pObject);
    assert(!result.m_pObject && node.GetNumChildren() == 8 && node.m_kChildren.m_usESize == 2);
    node.ReplaceNthObject(1, nullptr);
    assert(node.replacements == 4 && !last->m_pkParent && last->GetRefCount() == 1);
    assert(!node.GetChildAt(1) && node.GetChildAt(2) == first.m_pObject);
    assert(node.GetNumChildren() == 8 && node.m_kChildren.m_usESize == 1);

    Slots destination;
    destination.ReplaceNthObject(2, first.m_pObject);
    assert(first->m_pkParent == &destination && first->GetRefCount() == 2);
    assert(!node.m_kChildren.m_usESize && node.GetNumChildren() == 8);
    assert(destination.GetChildAt(2) == first.m_pObject && destination.replacements == 1);
    assert(node.NiNode_GetChildCount() == 0 && destination.NiNode_GetChildCount() == 1);
    assert(destination.GetNumChildren() == 3);
    const auto capacity = destination.m_kChildren.m_usMaxSize;
    const auto* entries = destination.m_kChildren.m_pBase;
    destination.NiNode_RemoveAllChildren();
    assert(!destination.GetNumChildren() && !destination.NiNode_GetChildCount());
    assert(destination.m_kChildren.m_pBase == entries && destination.m_kChildren.m_usMaxSize == capacity);
    assert(!entries[2].m_pObject && first->GetRefCount() == 1 && first->m_pkParent == &destination);
    destination.NiNode_RemoveAllChildren();
    assert(first->GetRefCount() == 1);
    first->m_pkParent = nullptr; // The PC bulk clear intentionally leaves this field alone.
    destination.AttachChildInAvailableSlot(first.m_pObject, true);
    assert(destination.GetNumChildren() == 1 && destination.NiNode_GetChildCount() == 1);
    destination.RemoveNthObject(0);
    assert(!first->m_pkParent && first->GetRefCount() == 1);
    std::puts("Win32 node slots: insert, replace, sparse counts, bulk clear and detachment passed");
}

void checkTempNodes()
{
    static_assert(sizeof(BSTempNode) == 0xb0 && sizeof(BSTempNodeManager) == 0xb0);
    static_assert(offsetof(BSTempNode, fTime) == 0xac);
    const auto live = NiRefObject::ms_lObjectCount;
    checkNodeAttachment();
    checkNodeSlots();
    assert(NiRefObject::ms_lObjectCount == live);
    {
        struct Timed final : BSTempNode {
            Timed(float time, unsigned tag, unsigned& trace) : BSTempNode(time), tag(tag), trace(trace) {}
            ~Timed() override { trace = trace * 10 + tag; }
            unsigned tag;
            unsigned& trace;
        };
        unsigned trace = 0;
        NiPointer<BSTempNodeManager> manager(new BSTempNodeManager);
        NiNode* root = manager.m_pObject;
        NiPointer<BSTempNode> survivor(new BSTempNode(6.0f));
        NiPointer<NiNode> ordinary(new NiNode(0));
        assert(root->GetRTTI() == &BSTempNodeManager::ms_kRTTI);
        assert(survivor->GetRTTI() == &BSTempNode::ms_kRTTI);
        assert(survivor->IsKindOfType(&NiNode::ms_kRTTI));
        root->AddObjectAt(0, ordinary.m_pObject);
        root->AddObjectAt(2, new Timed(1.0f, 2, trace));
        root->AddObjectAt(3, survivor.m_pObject);
        root->AddObjectAt(5, new Timed(2.0f, 5, trace));
        survivor->m_uFlags |= 2u;

        NiUpdateData data;
        data.fTime = 11.0f;
        root->UpdateDownwardPass(data, 0);
        assert(trace == 0 && survivor->fTime == 6.0f && root->GetNumChildren() == 6);
        data.fTime = 13.0f;
        root->UpdateSelectedDownwardPass(data, 0);
        assert(trace == 52 && survivor->fTime == 4.0f);
        assert(!root->GetChildAt(2) && root->GetChildAt(3) == survivor.m_pObject);
        data.fTime = 18.0f;
        root->UpdateRigidDownwardPass(data, 0);
        assert(survivor->fTime == 0.0f && !survivor->m_pkParent);
        assert(survivor->GetRefCount() == 1 && root->GetNumChildren() == 5);
        assert(root->m_kChildren.m_usESize == 1);
        assert(root->GetChildAt(0) == ordinary.m_pObject && ordinary->m_pkParent == root);
        root->AttachChildInAvailableSlot(new Timed(0.0f, 1, trace), true);
        assert(root->GetChildAt(1) && root->m_kChildren.m_usESize == 2);
        root->UpdateDownwardPass(data, 0);
        assert(trace == 521 && root->GetNumChildren() == 5 && root->m_kChildren.m_usESize == 1);
    }
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 temporary nodes: full, selected, rigid, sparse expiry and final release passed");
}
}
