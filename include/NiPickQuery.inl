#include "NiPick.h"
#include "NiPickTraversal.h"

// @fnv 0x00e98e20
// pdb: NiPick::PickObjects | NiPick.obj | retail, object-file run extension, low
// pdb params: kOrigin, kDir, bAppend
// pdb locals: bRet
bool NiPick::PerformPick(const NiPoint3& origin, const NiPoint3& direction, bool append)
{
    if (!append)
        m_pickResults.m_uiValidCount = 0;
    if (!NiPickIntersections::FindIntersections(origin, direction, *this, GetRoot()) || !m_pickResults.m_uiValidCount)
        return false;
    if (m_eSortType != NO_SORT && m_eIntersectType != BOUND_INTERSECT && m_pickResults.m_uiValidCount > 1)
    {
        if (m_ePickType == FIND_ALL)
            m_pickResults.SortResults();
        else
            m_pickResults.FindClosest();
    }
    return true;
}
