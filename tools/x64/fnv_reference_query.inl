#include "fnv_area_query.h"
#include "fnv_reference_query.h"

namespace {
template<class Visit>
bool VisitCell(TESObjectCELL& cell, const NiPoint3& a, float ra, const NiPoint3& b, float rb, Visit visit)
{
    const ScopedCellReferences guard(cell);
    return FnvArea::References(&cell.references, a, ra, b, rb, visit);
}
}

bool TESObjectCELL::GetReferencesInArea(const NiPoint3& a, float ra, const NiPoint3& b, float rb,
                                      bool (__cdecl* visit)(TESObjectREFR*, long), long value)
{
    return visit && VisitCell(*this, a, ra, b, rb, [=](TESObjectREFR* ref) { return visit(ref, value); });
}

void TESWorldSpace::EnumReferencesCloseToPoint(const NiPoint3& a, float ra, const NiPoint3& b, float rb,
                                              bool (__cdecl* visit)(TESObjectREFR*, long), long value)
{
    if (visit)
        FnvArea::Cells(*this, a, ra, b, rb, [&](TESObjectCELL* cell) {
            return cell->GetReferencesInArea(a, ra, b, rb, visit, value);
        });
}

// A reference pointer is NOT a Win32 long on x64. The menu needs a
// pointer-valued callback context, unlike TESDataHandler's numeric API.
void FnvArea::Around(TESObjectREFR* origin, float radius, Visitor callback, void* context)
{
    if (!origin || !callback)
        return;
    const auto* point = static_cast<const TESObjectREFR*>(origin)->GetPos();
    if (!point)
        return;
    auto visit = [&](TESObjectCELL* cell) {
        return VisitCell(*cell, *point, radius, *point, radius,
                         [=](TESObjectREFR* ref) { return callback(ref, context); });
    };
    if (auto* world = origin->GetParentWorldSpace())
        Cells(*world, *point, radius, *point, radius, visit);
    else if (auto* cell = origin->GetParentCell())
        visit(cell);
}
