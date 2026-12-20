#pragma once

#include <cstring>

class NiGeometry;
class NiVisibleArray;

// Non-owning snapshot of the two visible-array fields shared by culling
// and accumulation. The culler can replace the array during traversal.
struct NiVisibleGeometryRange
{
    explicit NiVisibleGeometryRange(const NiVisibleArray* array)
    {
        std::memcpy(&items, array, sizeof(items));
        count = Count(array);
    }

    static unsigned Count(const NiVisibleArray* array)
    {
        unsigned size;
        std::memcpy(&size, reinterpret_cast<const unsigned char*>(array) + sizeof(items), sizeof(size));
        return size;
    }

    NiGeometry** items;
    unsigned count;
};
