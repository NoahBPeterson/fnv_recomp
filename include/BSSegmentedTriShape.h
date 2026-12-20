#pragma once

#include "NiTriShape.h"
#include "NiLayoutCheck.h"

// PC 00A87140: the 0x14-byte segment records follow the triangle mesh
// indirectly. The single-segment mode is separate from the dirty bit.
class BSSegmentedTriShape : public NiTriShape
{
public:
    struct Segment
    {
        unsigned int start;
        unsigned int count;
        unsigned char enabled;
        unsigned int runCount;
        unsigned char selected;
    };
    Segment* segments;
    unsigned int segmentCount;
    bool dirty;
    bool singleSegment;

    BSSegmentedTriShape* IsSegmentedTriShape() const override
    {
        return const_cast<BSSegmentedTriShape*>(this);
    }
    void RenderImmediate(NiRenderer* renderer) override;
    void RenderWithRenderer(NiRenderer* renderer) override;
    unsigned int GetSegmentCount() const;
    bool IsSegmentEmpty(unsigned int index) const;
    void SetEntryActive(unsigned int index);
    void DisableEntry(unsigned int index);
    void FinalizeEntries();
    void ResetRecordSelection();
};

FNV_NI_LAYOUT_CHECK(Segment_stride, sizeof(BSSegmentedTriShape::Segment), 20, 20);
FNV_NI_LAYOUT_CHECK(Segment_enabled, offsetof(BSSegmentedTriShape::Segment, enabled), 8, 8);
FNV_NI_LAYOUT_CHECK(Segment_runCount, offsetof(BSSegmentedTriShape::Segment, runCount), 12, 12);
FNV_NI_LAYOUT_CHECK(Segment_selected, offsetof(BSSegmentedTriShape::Segment, selected), 16, 16);
FNV_NI_LAYOUT_CHECK(SegmentedShape_segments, offsetof(BSSegmentedTriShape, segments), 0xc4, sizeof(NiTriShape));
FNV_NI_LAYOUT_CHECK(SegmentedShape_count, offsetof(BSSegmentedTriShape, segmentCount), 0xc8, sizeof(NiTriShape) + 8);
FNV_NI_LAYOUT_CHECK(SegmentedShape_single, offsetof(BSSegmentedTriShape, singleSegment), 0xcd, sizeof(NiTriShape) + 13);
FNV_NI_LAYOUT_CHECK(SegmentedShape_size, sizeof(BSSegmentedTriShape), 0xd0, sizeof(NiTriShape) + 16);
