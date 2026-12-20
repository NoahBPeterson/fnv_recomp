// The reader and root are the same ones as in terrain_queue_smoke.inl.
// A renderer would prepare the mesh here, before publishing the block.
static TerrainRootReader distantRoot;
static unsigned int distantPreparations;
static void ObserveDistantPreparation(BGSDistantObjectBlock& block)
{
    assert(!block.flag21 && !block.IsInGlobalList());
    assert(!block.node.m_pObject || block.node->m_pkParent == distantRoot.GetLODObjectRoot());
    assert(!block.stinger.m_pObject || block.stinger->m_pkParent == distantRoot.GetLODObjectRoot());
    ++distantPreparations;
}

#include "distant_scene_bodies.inl"

static void CheckDistantScene()
{
    NiGeometry geometry;
    auto* data = new NiTriShapeData;
    geometry.m_spModelData = data;
    data->m_ucKeepFlags = 0xfe;
    data->m_ucCompressFlags = 0x6a;
    data->m_usDataFlags = 0xedc0;
    for (unsigned mask = 0; mask < 8; ++mask)
    {
        data->m_usDirtyFlags = static_cast<unsigned short>(0x8a53 | (mask << 12));
        SetDistantGeometryFlags(&geometry);
        assert(data->m_usDirtyFlags == 0xca53 && data->m_usDataFlags == 0xedc0);
        assert(!data->m_ucKeepFlags && data->m_ucCompressFlags == 1);
    }

    NiPointer<NiNode> target(new NiNode(0));
    NiPointer<NiAlphaProperty> old(new NiAlphaProperty);
    target->AttachProperty(old.m_pObject);
    assert(old->GetRefCount() == 2);
    SetDistantAlpha(target.m_pObject);
    assert(old->GetRefCount() == 1);
    NiPointer<NiAlphaProperty> replacement(
        static_cast<NiAlphaProperty*>(target->GetProperty(NiProperty::ALPHA)));
    assert(replacement.m_pObject && replacement.m_pObject != old.m_pObject);
    assert(replacement->GetRefCount() == 2 && replacement->m_uFlags == 0x12ec);
    assert(replacement->m_ucAlphaTestRef == 0x80);
    SetDistantAlpha(target.m_pObject);
    assert(replacement->GetRefCount() == 1);
    target->RemoveProperty(NiProperty::ALPHA);
    assert(!target->GetProperty(NiProperty::ALPHA));

    BGSDistantObjectBlock block{}, other{};
    assert(!block.IsInGlobalList() && !other.IsInGlobalList());
    block.AddSelfToGlobalList();
    other.AddSelfToGlobalList();
    block.AddSelfToGlobalList();
    block.AddSelfToGlobalList();
    assert(block.IsInGlobalList() && other.IsInGlobalList());
    block.RemoveFromGlobalList();
    assert(!block.IsInGlobalList() && other.IsInGlobalList());
    assert(g_011d8524.GetItem() == &other && !g_011d8524.GetNext());
    other.RemoveFromGlobalList();
    assert(!g_011d8524.GetItem() && !g_011d8524.GetNext());

    NiPointer<NiNode> parent(new NiNode(0));
    EnsureTerrainRoots(parent.m_pObject);
    auto* root = distantRoot.GetLODObjectRoot();
    NiPointer<NiAVObject> mesh(new NiCamera), stinger(new NiCamera);
    distantPreparations = 0;
    block.Attach();
    assert(!block.flag21 && !distantPreparations);
    block.mesh = mesh.m_pObject;
    block.stinger = stinger.m_pObject;
    block.Attach();
    block.Attach();
    assert(block.flag21 && block.IsInGlobalList() && distantPreparations == 1);
    assert(mesh->m_pkParent == root && stinger->m_pkParent == root);
    assert(mesh->GetRefCount() == 3 && stinger->GetRefCount() == 3);
    assert(!block.GetNode(false) && block.GetNode(true) == stinger.m_pObject);
    assert(DAT_011d8510 == 1 && !DAT_011d8514);

    // Exercise both an unwrapped LOD switch and a wrapped one.
    NiPointer<NiNode> wrapper(new NiNode(1)), next(new NiNode(1));
    NiPointer<NiAVObject> child(new NiCamera), newer(new NiCamera);
    wrapper->AttachChildInAvailableSlot(child.m_pObject, true);
    next->AttachChildInAvailableSlot(newer.m_pObject, true);
    block.flag21 = false;
    block.highPriority = true;
    block.previousMesh = mesh.m_pObject;
    block.previousStinger = stinger.m_pObject;
    block.mesh = child.m_pObject;
    // Remove the old standalone mesh via the direct (no node) branch first.
    block.Attach();
    assert(!mesh->m_pkParent && mesh->GetRefCount() == 1);
    assert(child->m_pkParent == root && !wrapper->GetAt(0));
    assert(!DAT_011d8510 && DAT_011d8514 == 1);
    assert(!block.previousMesh.m_pObject && !block.previousStinger.m_pObject);
    root->RemoveObject(child.m_pObject);
    wrapper->AttachChildInAvailableSlot(child.m_pObject, true);
    root->AttachChildInAvailableSlot(wrapper.m_pObject, true);
    block.flag21 = false;
    block.highPriority = false;
    block.previousMesh = child.m_pObject;
    block.mesh = newer.m_pObject;
    block.node = next.m_pObject;
    block.Attach();
    assert(!wrapper->m_pkParent && child->m_pkParent == wrapper.m_pObject);
    assert(next->m_pkParent == root && newer->m_pkParent == next.m_pObject);
    assert(block.GetNode(false) == next.m_pObject && distantPreparations == 3);
    assert(DAT_011d8510 == 1 && !DAT_011d8514);
    block.highPriorityFailed = true;
    block.Detach();
    block.Detach();
    assert(!block.IsInGlobalList() && block.flag21 && !block.highPriorityFailed);
    assert(!block.node.m_pObject && !block.mesh.m_pObject && !block.stinger.m_pObject);
    assert(!stinger->m_pkParent && stinger->GetRefCount() == 1);
    assert(!next->m_pkParent && next->GetRefCount() == 1);
    assert(!DAT_011d8510 && !DAT_011d8514);
    BGSTerrainManager::DeallocateStaticNodes();
}
