// Included after fnv_native_tes_cell.inl so both paths use the same cell lock.
#include "fnv_cell_placement.h"
#include "ExtraTeleport.h"
#include "TESBoundObject.h"
#include "Setting.h"

extern Setting g_011ca0a8;

namespace {
// 00568e50 -> 00418460 reads ExtraTeleport (0x2b), not radio data.
// A door's own point is on the far side: use its partner's return location.
TeleportableReference* PlacementTeleport(TESObjectREFR& ref)
{
    auto* extra = static_cast<ExtraTeleport*>(ref.GetExtraData()->GetExtraData(0x2b));
    return extra ? extra->data : nullptr;
}
}

void TESObjectCELL::TESObjectCELL_GetCOCPlacementInfo(NiPoint3* position, NiPoint3* rotation)
{
    if (!FnvTES::Placement::Begin(GetCellGridX(), GetCellGridY(), IsCellInterior(),
                                  g_011ca0a8.GetBoolValue(), *position, *rotation))
        return;
    LoadAllTempData();
    TESObjectCELL_DetermineCOCPlacement(position, rotation);
}

void TESObjectCELL::TESObjectCELL_DetermineCOCPlacement(NiPoint3* position, NiPoint3* rotation)
{
    FnvTES::Placement::Candidates candidates;
    const bool interior = IsCellInterior();
    {
        const ScopedCellReferences guard(*this);
        for (auto* node = &references; node && node->m_item; node = node->m_pkNext)
        {
            const auto& ref = *node->m_item;
            if (static_cast<const TESForm&>(ref).IsDeleted())
                continue;
            auto* base = ref.GetObjectReference();
            const auto* point = ref.GetPos();
            if (base && point && (interior || IsPointInCell(*point)))
                candidates.Reference(base->GetFormID(), base->GetFormType(), *point, ref.GetAngleOnReference());
            if (candidates.NeedsDoor())
            {
                auto* data = PlacementTeleport(*node->m_item);
                if (data && data->m_pLinkedDoorReference)
                {
                    auto* back = PlacementTeleport(*data->m_pLinkedDoorReference);
                    if (back && (interior || IsPointInCell(back->position)))
                        candidates.Door(back->position);
                }
            }
        }
    }
    candidates.Apply(*position, *rotation);
    if (!interior)
    {
        if (auto* terrain = GetLandscape())
        {
            float height = 0.0f;
            terrain->GetLandHeightAtPosition(*position, height);
            FnvTES::Placement::RaiseToSurface(*position, height, GetWaterHeight());
        }
    }
}
