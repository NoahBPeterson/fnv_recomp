// PC 00541b80, 0054c030 and 00552dc0. Included after the native cell
// methods so reference iteration uses the same lock as AddReference.
#include "fnv_world_factory.h"

void TESObjectCELL_InitStatics()
{
    NiPoint3 center;
    center.x = center.y = center.z = 0;
    DAT_011ca08c = 0;
    g_011ca0d8 = TESObjectCELL_CreateWorld(center);
    FnvCellPhysics::ClampSeenRadius();
}

// 00541c00: the wrapper owns its entity listeners; the activation
// listener alone belongs to the static cell state.
void TESObjectCELL_KillStatics()
{
    FnvCellPhysics::DetachActivation(g_011ca0d8.m_pObject);
    FnvCellPhysics::DestroyActivation();
    g_011ca0d8 = static_cast<bhkWorld*>(nullptr);
    FnvCellPhysics::ClearExteriorWater();
}

float HK2NI(float);

void TESObjectCELL::CalcRefCenterPoint(NiPoint3& center)
{
    const ScopedCellReferences guard(*this);
    FnvCellPhysics::Bounds box(HK2NI(FnvCellPhysics::InteriorSize));
    for (auto* node = &references; node; node = node->m_pkNext)
    {
        auto* ref = node->m_item;
        if (!ref || !ref->data.m_pPlacedObject ||
            !box.Includes(ref->data.m_pPlacedObject->cFormType))
            continue;
        if (box.Add(ref->data.Location))
            continue;
        if (ref->m_Extra.GetExtraData(0x0f)) // ExtraStartingPosition
        {
            Warning("CELL: restoring editor position for %s (%08X)", ref->GetName(), ref->GetFormID());
            ref->SetLocationOnReference(ref->GetEditorPosition());
            if (box.Add(ref->data.Location, true))
                continue;
        }
        Warning("CELL: moving out-of-bounds %s (%08X) to COC", ref->GetName(), ref->GetFormID());
        NiPoint3 start, rotation;
        TESObjectCELL_GetCOCPlacementInfo(&start, &rotation);
        ref->SetLocationOnReference(start);
        // A fallback marker does not contribute to the bounding box.
    }
    if (box.TooWide())
        Warning("CELL: %s (%08X) exceeds the physics extent (%g, %g, %g; limit %g)",
                GetName(), GetFormID(), box.Span(0), box.Span(1), box.Span(2), box.spanLimit);
    center.x = box.Mid(0);
    center.y = box.Mid(1);
    center.z = box.Mid(2);
}

void TESObjectCELL::InitHavok()
{
    FnvCellPhysics::Initialize(IsCellInterior(), extraData,
        [this] { return FnvCellPhysics::CreateInterior(*this); },
        FnvCellPhysics::FinishWorld, [] {
            AutoMemContext context(static_cast<MEM_CONTEXT>(0x10), true, __FILE__, __LINE__);
            return new CellMopp;
        });
}
