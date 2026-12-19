#pragma once

#include "hkpWorldDeletionListener.h"
#include "hkpPhantomOverlapListener.h"
#include "hkpWorldPostSimulationListener.h"
#include "hkpPhantom.h"

namespace bpb {
struct hkpBroadPhaseBorder : hkReferencedObject,
                             hkpWorldDeletionListener,
                             hkpPhantomOverlapListener,
                             hkpWorldPostSimulationListener
{
    hkpBroadPhaseBorder(hkpWorld* world, int type, bool postponeAndSortCallbacks);
    ~hkpBroadPhaseBorder() override;
    void WorldDeletedCallback(hkpWorld*) override;
    void postSimulationCallback(hkpWorld*) override;
    void maxPositionExceededCallback(hkpEntity*);
    void createPhantom(hkpWorld* world, const hkAabb& aabb, int i);
    hkpWorld* m_pOwningWorld;
    hkpPhantom* m_kPhantoms[6]{};
    int m_type;
    bool m_bPostponeAndSortCallbacks;
    hkArray<void*> m_kPostponedCallbacks;
};
}
