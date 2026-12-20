// The segment rows, selection methods, range test, setting and cell-state
// predicate are production code. Supply just the map and receiver storage.
struct SegmentCell
{
    unsigned char cCellState;
    float loadedFade = 0;
    unsigned char attachmentState[8]{};
#include "cell_lod_fields.inl"
};

struct SegmentWorld
{
    SegmentCell* cells[4]{};
    unsigned calls = 0;
    unsigned visits = 0;

    SegmentCell* GetCellFromWorldCoord(const NiPoint3& position)
    {
        ++visits;
        assert(position.y == 4096 && position.z == 20);
        return position.x < 0 ? cells[0] : cells[2];
    }

    SegmentCell* GetCellAtGridPosition(int x, int y)
    {
        assert(x == -2 + static_cast<int>(calls / 2) && y == -1 + static_cast<int>(calls % 2));
        assert(calls < 4);
        return cells[calls++];
    }
};

struct SegmentTES
{
    int iCurrentGridX, iCurrentGridY;
    SegmentWorld* pWorldSpace;
    bool IsCellBuffered(SegmentCell*, bool);
};
static SegmentTES segmentTES{};

struct SegmentShape
{
    using Segment = BSSegmentedTriShape::Segment;
    Segment* segments;
    unsigned int segmentCount;
    bool dirty, singleSegment;
    NiPointer<NiGeometryData> m_spModelData;

    unsigned int GetSegmentCount() const;
    bool IsSegmentEmpty(unsigned int index) const;
    void DisableEntry(unsigned int index);
    void SetEntryActive(unsigned int index);
    void FinalizeEntries();
    void ResetRecordSelection();
};

struct SegmentNode
{
    unsigned int iLevel = 2;
    short m_sX = -2, m_sY = -1;
    bool InRange();
    void UpdateWaterVisibility(SegmentShape*, bool);
};

#include "terrain_segment_bodies.inl"

static void CheckTerrainSegments()
{
    SegmentWorld world;
    SegmentNode node;
    const auto saved = g_011c63cc.GetUInt();
    g_011c63cc.uValue.u = 5;
    segmentTES.pWorldSpace = &world;
    for (int x = -6; x <= 3; ++x)
        for (int y = -5; y <= 4; ++y)
        {
            segmentTES.iCurrentGridX = x;
            segmentTES.iCurrentGridY = y;
            assert(node.InRange() == (x >= -5 && x <= 2 && y >= -4 && y <= 3));
        }
    segmentTES.iCurrentGridX = segmentTES.iCurrentGridY = 0;
    SegmentShape::Segment items[] = {
        {0, 2}, {9, 0}, {2, 3}, {5, 4}, {9, 0}, {17, 5}
    };
    SegmentShape shape{items, 6, false, false, {}};
    auto* data = new NiTriShapeData;
    data->m_usTriangles = 14;
    shape.m_spModelData = data;
    for (unsigned i = 0; i < 6; ++i)
        shape.SetEntryActive(i);
    shape.DisableEntry(3);
    shape.singleSegment = true;
    assert(shape.GetSegmentCount() == 1 && shape.dirty);
    shape.FinalizeEntries();
    assert(!shape.dirty && items[0].selected && items[0].runCount == 5);
    assert(items[4].selected && items[4].start == 17 && items[4].runCount == 5);
    assert(!items[1].selected && !items[2].selected && !items[3].selected && !items[5].selected);
    shape.DisableEntry(0);
    shape.ResetRecordSelection();
    assert(!items[0].enabled && items[0].selected && items[0].runCount == 14);
    assert(!items[1].enabled && items[3].enabled && !items[4].selected);
    shape.FinalizeEntries();
    assert(items[0].runCount == 14 && !shape.dirty);
    node.UpdateWaterVisibility(nullptr, false);
    node.UpdateWaterVisibility(&shape, false);
    assert(world.calls == 1);
    shape.singleSegment = false;
    SegmentCell a{5}, b{6};
    world.cells[0] = &a;
    world.cells[1] = &a;
    world.cells[3] = &b;
    for (unsigned state = 0; state < 8; ++state)
    {
        a.cCellState = static_cast<unsigned char>(state);
        world.calls = 0;
        node.UpdateWaterVisibility(&shape, false);
        assert(world.calls == 4 && !shape.dirty);
        assert(items[0].enabled == (state != 5 && state != 6));
        assert(!items[1].enabled && items[2].enabled && !items[3].enabled);
    }
    // Water hides as soon as a cell is buffered. A building stays until
    // high detail has replaced it. A missing cell must not be dereferenced.
    using Byte = SegmentCell::LODByte;
    a.LODState(Byte::ToLow) = 1;
    a.LODState(Byte::Force) = 2;
    a.LODFadeTimer() = 42;
    a.FadeToHighDetail();
    assert(a.attachmentState[2] == 1 && !a.attachmentState[3] && a.loadedFade == 0);
    a.LODFadeTimer() = 0.125f;
    a.FadeToHighDetail();
    assert(a.loadedFade == 0.125f && a.attachmentState[6] == 2 && !a.GetLODFadeState());

    BGSDistantObjectBlock block{};
    NiPointer<NiNode> root(new NiNode(2)), branch(new NiNode(1));
    NiPointer<NiAVObject> left(new NiCamera), right(new NiCamera);
    block.mesh = left.m_pObject;
    block.stinger = root.m_pObject;
    assert(block.GetMesh(false) == left.m_pObject && !block.GetMesh(true));
    assert(block.GetNode(true) == root.m_pObject && !block.GetNode(false));
    root->AttachChildInAvailableSlot(branch.m_pObject, true);
    branch->AttachChildInAvailableSlot(left.m_pObject, true);
    root->AttachChildInAvailableSlot(right.m_pObject, true);
    left->m_kWorld.m_Translate = NiPoint3(-128, 4096, 20);
    right->m_kWorld.m_Translate = NiPoint3(128, 4096, 20);
    const auto refs = left->GetRefCount();
    for (unsigned state = 0; state < 8; ++state)
        for (unsigned char fade : {0, 1, 0x80})
        {
            a.cCellState = static_cast<unsigned char>(state);
            a.LODState(Byte::HideDistant) = fade;
            const bool hidden = (state == 5 || state == 6) && fade;
            world.calls = world.visits = 0;
            UpdateLoadedSegments(&shape, &world, 2, -2, -1, true);
            assert(world.calls == 4 && !shape.dirty);
            assert(items[0].enabled == !hidden && !items[1].enabled);
            assert(items[2].enabled && items[3].enabled);
            block.UpdateStingerVisibility(root.m_pObject, 2, 0xfffe, 0xffff);
            assert(world.visits == 2 && left->GetAppCulled_00456610() == hidden);
            assert(!right->GetAppCulled_00456610());
        }
    block.EnableStingerRenderAll(root.m_pObject, false);
    assert(root->GetAppCulled_00456610() && branch->GetAppCulled_00456610());
    assert(left->GetAppCulled_00456610() && right->GetAppCulled_00456610());
    block.EnableAllStingerVisibility(root.m_pObject);
    assert(!root->GetAppCulled_00456610() && !branch->GetAppCulled_00456610());
    assert(!left->GetAppCulled_00456610() && !right->GetAppCulled_00456610());
    assert(left->GetRefCount() == refs);

    segmentTES.iCurrentGridY = 4;
    node.UpdateWaterVisibility(&shape, false);
    assert(world.calls == 4 && items[0].runCount == 14 && items[3].enabled);
    g_011c63cc.uValue.u = saved;
    segmentTES = {};
}
