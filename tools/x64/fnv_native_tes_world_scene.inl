#include "fnv_startup_world.h"
#include "BSTempNode.h"
#include "fnv_native_clear_z_node.h"
#include "BSCullingProcess.h"
#include "BSShaderAccumulator.h"
#include "NiRTTI.h"
#include "NiUpdateData.h"

// @fnv 0x00fba9c0
const NiRTTI BSClearZNode::ms_RTTI("BSClearZNode", &NiNode::ms_kRTTI);

void ExteriorCellLoader_Release();
TES::~TES()
{
    FnvStartup::CancelWorldFiles();
    FnvStartup::ShutdownWorld(*this);
    ExteriorCellLoader_Release();
    FnvStartup::StopWorldLoadingServices();
}

// 0x00451530 is the aggregate of both cell-test flags.
bool TES::IsTraveling() { return bRunningCellTests || bRunningCellTests2; }

// @fnv 0x00bc2980
BSClearZNode::BSClearZNode()
    : NiNode(0), useCustomFrustum(false), clearEnabled(false), farPlane(283840.0f), nearPlane(100.0f)
{
}

// 0x00bc29e0 resets these fields before NiNode cleanup.
BSClearZNode::~BSClearZNode()
{
    useCustomFrustum = clearEnabled = false;
    farPlane = 283840.0f;
    nearPlane = 100.0f;
}

// @fnv 0x00bc29c0
void BSClearZNode::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiNode::GetViewerStrings(strings);
}

// @fnv 0x00bc29d0
const NiRTTI* BSClearZNode::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00bc2a30
NiObject* BSClearZNode::MakeClone(CloningProcess& process)
{
    // Only the inherited node state is copied; the frustum keeps its defaults.
    auto* copy = new BSClearZNode;
    NiNode::CopyMemberData(copy, process);
    return copy;
}

// 0x00bc2ae0. This branch marks its children as LOD for accumulation.
void BSClearZNode::OnVisible(NiCullingProcess& culler)
{
    auto* bsCuller = dynamic_cast<BSCullingProcess*>(&culler);
    auto* accumulator = bsCuller
        ? dynamic_cast<BSShaderAccumulator*>(bsCuller->m_acRendererDataA.m_pObject) : nullptr;
    if (accumulator)
    {
        accumulator->bAccumulate = false;
        accumulator->eAccumulationMode = BSShaderAccumulator::BSSA_ACCUMLOD;
    }
    NiNode::OnVisible(culler);
    if (accumulator)
    {
        accumulator->bAccumulate = true;
        accumulator->eAccumulationMode = BSShaderAccumulator::BSSA_ACCUMNORMAL;
    }
}

// 0x00450c50 is called after Main publishes g_TES; the water constructor
// attaches its root to that world.
void TES::InitializeWater()
{
    AutoMemContext memory(0x1d, true, __FILE__, __LINE__);
    pWaterSystem = FnvStartup::CreateWorldWater();
}
