// src/gamebryo2.2/corelibs/nimain/nisortadjustnode.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nisortadjustnode.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiSortAdjustNode.h"
#include "../../../../include/NiCullingProcess.h"
#include "../../../../include/NiGeometry.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiVisibleGeometryRange.h"
#include "fnv_native_stream_bytes.h"
#include <memory>

namespace {
constexpr unsigned kNoLegacyLink = 0x14000004;
}

// @fnv 0x00fb6350
const NiRTTI NiSortAdjustNode::ms_RTTI("NiSortAdjustNode", &NiNode::ms_kRTTI);

// Inlined into the factory and clone in the PC executable.
NiSortAdjustNode::NiSortAdjustNode() : NiNode(0), m_eSortingMode(0) {}

// PC deleting destructor 0x00a95320.
NiSortAdjustNode::~NiSortAdjustNode() = default;

// @fnv 0x00a95310
const NiRTTI* NiSortAdjustNode::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a952a0
NiObject* __cdecl NiSortAdjustNode::CreateObject() { return new NiSortAdjustNode; }

// @fnv 0x00a953b0
NiObject* NiSortAdjustNode::MakeClone(CloningProcess& process)
{
    auto copy = std::make_unique<NiSortAdjustNode>();
    NiNode::CopyMemberData(copy.get(), process);
    copy->m_eSortingMode = m_eSortingMode;
    return copy.release();
}

// @fnv 0x00a95440
void NiSortAdjustNode::LoadBinary(NiStream& stream)
{
    NiNode::LoadBinary(stream);
    int mode;
    FnvStartup::ReadStreamValue(stream, mode);
    // The PC comparison is signed; negative values survive.
    m_eSortingMode = mode >= 2 ? 0 : mode;
    if (stream.m_uiNifFileVersion < kNoLegacyLink)
        stream.ReadLinkID();
}

// @fnv 0x00a95410
void NiSortAdjustNode::LinkObject(NiStream& stream)
{
    NiNode::LinkObject(stream);
    if (stream.m_uiNifFileVersion < kNoLegacyLink)
        stream.GetLoadedObject();
}

// @fnv 0x00a954b0
void NiSortAdjustNode::SaveBinary(NiStream& stream)
{
    NiNode::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_eSortingMode);
}

// @fnv 0x00a952e0
bool NiSortAdjustNode::IsEqual(NiObject* object) const
{
    return NiNode::IsEqual(object) &&
           m_eSortingMode == static_cast<const NiSortAdjustNode*>(object)->m_eSortingMode;
}

// @fnv 0x00a95350
void NiSortAdjustNode::OnVisible(NiCullingProcess& culler)
{
    const bool noSort = m_eSortingMode == 1;
    const unsigned first = NiVisibleGeometryRange::Count(static_cast<NiVisibleArray*>(culler.m_pkVisibleSet));
    NiNode::OnVisible(culler);
    const NiVisibleGeometryRange visible(static_cast<NiVisibleArray*>(culler.m_pkVisibleSet));
    for (unsigned i = first; i < visible.count; ++i) {
        auto& flags = visible.items[i]->m_uFlags;
        if (noSort)
            flags |= 0x40u;
        else
            flags &= ~0x40u;
    }
}

// @fnv 0x00a95290
void NiSortAdjustNode::ProcessClone(CloningProcess& process)
{
    NiNode::ProcessClone(process);
}
