#pragma once

#include "PathingLocation.h"
#include "PathingSearchRayCast.h"
#include "BSSimpleArray.h"
#include <vector>
#include <new>

struct RayCastItem {
    const NavMeshInfo* m_pNavigationMesh;
    unsigned short triangleIndex;
    unsigned short unk06;
    unsigned int unk08;
    NiPoint3 location;
};

struct RayCastParam {
    unsigned type;
    PathingRequest* pRequest;
    PathingLocation startLoc;
    PathingLocation endLoc;
    std::vector<RayCastItem> pathArray;
};

struct PathingSolutionExt {
    unsigned unk00 = 0;
    unsigned status = 0;
    std::vector<PathingLocation> locations;

    // 006cf940. The destination belongs to the caller; use its virtual
    // allocator and never relocate live PathingLocation objects as bytes.
    void CopyTo(void* destination) const {
        auto& out = *static_cast<BSSimpleArray<PathingLocation, 1024>*>(destination);
        const auto count = static_cast<unsigned>(locations.size());
        if (count > out.SimpleArrayStorage) {
            auto* replacement = out._Allocate(count);
            if (!replacement) throw std::bad_alloc();
            while (out.iSize) out.pBuffer[--out.iSize].~PathingLocation();
            if (out.pBuffer) out._Deallocate(out.pBuffer);
            out.pBuffer = replacement;
            out.SimpleArrayStorage = count;
        }
        while (out.iSize > count) out.pBuffer[--out.iSize].~PathingLocation();
        for (unsigned i = 0; i < count; ++i) {
            if (i == out.iSize) {
                new (out.pBuffer + i) PathingLocation();
                ++out.iSize;
            }
            out.pBuffer[i] = locations[i];
        }
    }
};

namespace FnvPaths {
// On worker threads defer physics queries to the next frame. The same
// request on the frame thread runs the existing search immediately.
unsigned RayPath(PathingRequest*, PathingLocation* start, PathingLocation* goal,
                 void* locations, const BSSimpleArray<RayCastItem, 1024>* edges, bool atStart);
}
