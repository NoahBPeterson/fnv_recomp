// Native CELL scene lifecycle. Included after the CELL and LAND definitions.
#include "NiBound.h"
#include "NiRTTI.h"
#include "NiUpdateData.h"
#include "fnv_land_surface.h"
#include "fnv_marker_overlap.h"
#include "BSMultiBoundOBB.h"
#include "ExtraActivateRefChildren.h"
#include "ExtraMultiBound.h"
#include "ExtraMultiBoundData.h"
#include "ExtraMultiBoundRef.h"
#include "ExtraPrimitive.h"
#include "ExtraRoom.h"
#include "ExtraRoomRefData.h"
#include "InventoryChanges.h"
#include "TESScriptableForm.h"
#include "fnv_native_cell_bounds.inl"
#include "LoadedAreaBound.h"

// TES construction, destruction and cell updates share this owning pointer.
// This unit includes the Gamebryo template bodies and the complete pointee.
template class NiPointer<LoadedAreaBound>;

class NativeMarkerIndex : public FnvCellScene::Overlaps<TESObjectREFR> {};

// 004b1e80 is already supplied by globalfunc.cpp.
#ifndef _WINDEF_
struct tagRECT { long left, top, right, bottom; };
#endif
bool TES_LineVsRect(const tagRECT*, const NiPoint3*, const NiPoint3*, NiPoint3*);

namespace {
bool CellBoundaryCrossed(int x, int y, FnvCellScene::Projection::Point a, FnvCellScene::Projection::Point b)
{
    const tagRECT rect{x*4096, (y+1)*4096, (x+1)*4096, y*4096};
    NiPoint3 start, end, intersection;
    start.x = a.x; start.y = a.y; start.z = 0;
    end.x = b.x; end.y = b.y; end.z = 0;
    return TES_LineVsRect(&rect, &start, &end, &intersection);
}

unsigned MarkerID(TESObjectREFR& ref)
{
    auto* base = ref.GetObjectReference();
    const auto id = base ? base->GetFormID() : 0u;
    return id == 0x15 || id == 0x1f ? id : 0u;
}

NiMatrix3 MarkerOrientation(TESObjectREFR& ref)
{
    const auto& a = ref.GetAngleOnReference();
    NiMatrix3 rotation;
    rotation.FromEulerAnglesXYZ(a.x, a.y, a.z);
    return rotation;
}
}


// 00438f50 copies exactly three 32-bit floats. The saved value is a vector,
// not the address-sized field in ExtraMultiBoundData that points at it.
class Point3Offset
{
public:
    NiPoint3 half;
};

const NiPoint3& TESObjectREFR::TESObjectREFR_GetMultiBoundHalfExtent() // 00569880
{
    auto* data = static_cast<ExtraMultiBoundData*>(GetExtraData()->GetExtraData(0x62));
    auto* primitive = static_cast<ExtraPrimitive*>(GetExtraData()->GetExtraData(0x6b));
    if (primitive && primitive->m_pPrimitive)
    {
        const auto& radii = primitive->m_pPrimitive->m_kRadii;
        if (data && data->pBound)
            data->pBound->half = radii;
        return radii;
    }
    static const NiPoint3 fallback(100.0f, 100.0f, 100.0f); // 00f37b70
    return data && data->pBound ? data->pBound->half : fallback;
}

void TESWorldSpace::AddMultiBoundRef(TESObjectREFR* ref)
{
    if (!ref || !MarkerID(*ref))
        return;
    auto* position = static_cast<const TESObjectREFR&>(*ref).GetPos();
    if (!position)
        return;
    const auto rotation = MarkerOrientation(*ref);
    if (!pOverlappedMultiboundMap)
        pOverlappedMultiboundMap = new NativeMarkerIndex;
    pOverlappedMultiboundMap->Add(ref, *position, ref->TESObjectREFR_GetMultiBoundHalfExtent(),
                                 rotation.m_pEntry, CellBoundaryCrossed);
}

void TESWorldSpace::ClearMultiBoundRefs()
{
    delete pOverlappedMultiboundMap;
    pOverlappedMultiboundMap = nullptr;
}

namespace {
TESObjectREFR* MarkerParent(TESObjectREFR& ref)
{
    auto* link = static_cast<ExtraMultiBoundRef*>(ref.GetExtraData()->GetExtraData(0x63));
    return link ? link->m_pReference : nullptr;
}

bool CellScripted(TESObjectREFR& ref)
{
    auto* base = ref.GetObjectReference();
    if (!base || ref.IsActor())
        return false;
    auto* scriptable = dynamic_cast<TESScriptableForm*>(base);
    if (scriptable && scriptable->m_pFormScript)
        return true;
    const auto type = base->GetFormType();
    if (type != 0x1b && type != 0x2a && type != 0x2b)
        return false;
    auto* changes = InventoryChanges::CreateForReference(&ref);
    return changes && changes->HasScript();
}

BSMultiBoundNode* MakeCellMarker(TESObjectREFR& ref)
{
    const unsigned id = MarkerID(ref);
    if (!id || static_cast<const TESForm&>(ref).IsDeleted())
        return nullptr;
    auto* list = ref.GetExtraData();
    if (auto* room = static_cast<ExtraRoom*>(list->GetExtraData(0x79)))
        if (room->spRoom.m_pObject)
            return room->spRoom.m_pObject;

    auto* roomData = static_cast<ExtraRoomRefData*>(list->GetExtraData(0x7b));
    if (id == 0x1f && (!roomData || !roomData->pData || !roomData->pData->bIsMaster))
        return nullptr;

    auto* extra = static_cast<ExtraMultiBound*>(list->GetExtraData(0x61));
    NiPointer<BSMultiBound> bound(extra && id != 0x1f && extra->spBound.m_pObject
                                    ? extra->spBound.m_pObject : nullptr);
    if (!bound.m_pObject)
        bound = new BSMultiBound;
    const auto& angles = ref.GetAngleOnReference();
    if (!bound->spShape.m_pObject)
    {
        const bool rotated = std::fabs(angles.x) >= 0.01f || std::fabs(angles.y) >= 0.01f ||
                             std::fabs(angles.z) >= 0.01f;
        BSMultiBoundAABB* box = rotated ? new BSMultiBoundOBB : new BSMultiBoundAABB;
        bound->SetShape(box);
        box->HalfExtents = ref.TESObjectREFR_GetMultiBoundHalfExtent();
    }

    auto* shape = bound->spShape.m_pObject;
    shape->SetGridPosition(*static_cast<const TESObjectREFR&>(ref).GetPos());
    if (auto* obb = dynamic_cast<BSMultiBoundOBB*>(shape))
    {
        const auto rotation = MarkerOrientation(ref);
        std::memcpy(obb->axis, rotation.m_pEntry, sizeof obb->axis);
    }
    // 00569920 and 005699b0 cache different objects: the marker holds the
    // bound while the room owns a node. Each cell creates its own marker node.
    auto* node = id == 0x1f ? new BSMultiBoundRoom : new BSMultiBoundNode;
    node->SetMultiBound(bound.m_pObject);
    node->UpdateWorldBound();
    if (id == 0x1f)
    {
        list->SetRoomNode(static_cast<BSMultiBoundRoom*>(node));
        for (auto* link = &roomData->pData->kLinkedRooms; link && link->m_item; link = link->m_pkNext)
        {
            link->m_item->GetExtraData()->AddRoomLinkedRoomRef(&ref);
            list->AddRoomLinkedRoomRef(link->m_item);
        }
    }
    else
        list->SetMultiBound(bound.m_pObject);
    return node;
}
} // namespace

void TESObjectCELL::CreateLoadedData() // 00544ce0
{
    auto scene = std::make_unique<NativeCellSceneRoot>();
    {
        const ScopedCellReferences guard(*this);
        for (auto* item = &references; item && item->m_item; item = item->m_pkNext)
        {
            auto* ref = item->m_item;
            if (static_cast<const TESForm&>(*ref).IsDeleted() &&
                (!g_BGSSaveLoadGame || !g_BGSSaveLoadGame->GetSaveGameLoading()))
                continue;
            if (MarkerID(*ref))
            {
                scene->markers.Resolve(ref, MakeCellMarker);
                if (MarkerParent(*ref))
                    scene->markers.DeferParent(ref);
                continue;
            }
            if (CellScripted(*ref))
                scene->scripted.push_back(ref);
            auto* timer = static_cast<ExtraActivateRefChildren*>(ref->GetExtraData()->GetExtraData(0x54));
            if (timer && timer->f > 0.0f)
                scene->activating.push_back(ref);
        }
    }
    std::reverse(scene->scripted.begin(), scene->scripted.end());
    std::reverse(scene->activating.begin(), scene->activating.end());
    scene->markers.Connect(MarkerParent, MakeCellMarker);
    auto* world = GetParentWorldSpace();
    if (auto* index = world ? world->pOverlappedMultiboundMap : nullptr)
        if (auto* list = index->Find(GetCellGridX(), GetCellGridY()))
            for (auto it = list->rbegin(); it != list->rend(); ++it)
                scene->markers.Resolve(*it, MakeCellMarker);
    delete loadedData;
    loadedData = scene.release();
}


BSPortalGraph* TESObjectCELL::GetPortalGraph()
{
    auto* world = IsCellInterior() ? nullptr : GetParentWorldSpace();
    return FnvCellScene::AcquireGraph(portalGraph, world ? &world->spPortalGraph.node : nullptr);
}

namespace {
NiNode* CreateTerrainBranch(unsigned)
{
    NiPointer<BSMultiBound> bound(new BSMultiBound);
    bound->SetShape(new BSMultiBoundAABB);
    auto* node = new BSMultiBoundNode;
    node->unkB0 = 1;
    node->SetMultiBound(bound.m_pObject);
    return node;
}
}

NiNode* TESObjectCELL::Load3D()
{
    AutoMemContext context(static_cast<MEM_CONTEXT>(0x1a), true, __FILE__, __LINE__);
    if (!Get3D_00545cb0())
    {
        const auto previous = cCellState;
        cCellState = 2;
        attachmentState[5] = 0;
        FnvCellScene::Tree tree;
        if (!tree.Create(static_cast<unsigned>(DAT_011ca08c), CreateTerrainBranch))
        {
            cCellState = previous;
            return nullptr;
        }
        NiUpdateData update(0.0f, false, false);
        tree.root->NiAVObject::Update(update);
        CreateLoadedData();
        static_cast<FnvCellScene::Tree&>(*loadedData) = tree;
        AttachMultiBoundNodes();
        InitHavok();
        if (auto* save = g_BGSSaveLoadGame)
            if (!save->GetSaveGameLoading())
            {
                const ScopedCellLoadChanges guard(save);
                save->FormReconstructionMap(this);
                if (!save->GetDeferInitForms())
                    save->InitForms(false);
            }
        cCellState = 3;
    }
    FnvCellScene::EnsurePortalRoot(GetPortalGraph()->portalRoot);
    return Get3D_00545cb0();
}

void TESObjectCELL::AttachMultiBoundNodes()
{
    auto* child = GetCellChildAt(FnvCellScene::MultiBounds);
    auto* parent = child ? child->IsSceneNode() : nullptr;
    if (!parent || !loadedData)
        return;
    loadedData->markers.AttachRoots(*parent);
}

void TESObjectLAND::UpdateLandBounds()
{
    if (!surface)
        return;
    for (unsigned i = 0; i < FnvCellScene::Blocks; ++i)
    {
        auto* branch = GetQuadLandNode(i);
        auto* node = branch ? branch->IsMultiBoundNode() : nullptr;
        auto* bound = node ? node->spMultiBound.m_pObject : nullptr;
        auto* shape = bound ? bound->spShape.m_pObject : nullptr;
        if (!shape)
            continue;
        // Each branch is created with its own AABB by CreateTerrainBranch.
        auto* box = dynamic_cast<BSMultiBoundAABB*>(shape);
        FnvTES::LandSurface::Bounds limits;
        if (box && surface->GetBounds(i, limits))
        {
            box->Center.x = limits.center.x;
            box->Center.y = limits.center.y;
            box->Center.z = limits.center.z;
            box->HalfExtents.x = limits.extent.x;
            box->HalfExtents.y = limits.extent.y;
            box->HalfExtents.z = limits.extent.z;
            node->UpdateWorldBound();
        }
    }
}
