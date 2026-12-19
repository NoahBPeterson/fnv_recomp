#pragma once
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>

class TESObjectCELL;

// 004ba490: each slot borrows one CELL, not a four-byte address.
class GridCell
{
public:
    TESObjectCELL* pCell = nullptr;
};
static_assert(sizeof(GridCell) == sizeof(void*), "one native pointer per world grid slot");

namespace FnvStartup {
// 004bc4c0: PC uses the five-cell minimum and rounds up to an odd side.
inline unsigned GridSide(unsigned requested)
{
    const unsigned side = requested < 5 ? 5 : requested | 1u;
    // TES also reserves (side + 1)^2 exterior buffer entries in an unsigned count.
    if (side >= 65535 || side > (std::numeric_limits<std::size_t>::max)() / sizeof(GridCell) / side)
        throw std::length_error("World cell grid exceeds native storage");
    return side;
}

class WorldGridSlots
{
    const unsigned side;
    std::unique_ptr<GridCell[]> slots;
public:
    explicit WorldGridSlots(unsigned requested)
        : side(GridSide(requested)), slots(std::make_unique<GridCell[]>(static_cast<std::size_t>(side) * side)) {}

    unsigned Side() const noexcept { return side; }
    GridCell* Get(unsigned x, unsigned y) const noexcept
    {
        if (x >= side || y >= side)
            return nullptr;
        return &slots[static_cast<std::size_t>(x) * side + y];
    }
    TESObjectCELL* Center() const noexcept { return Get(side / 2, side / 2)->pCell; }
    // 00457620: exact negative boundaries belong to the cell starting
    // there. A fraction below the boundary belongs to the preceding cell.
    TESObjectCELL* LandCell(float x, float y, int centerX, int centerY) const noexcept
    {
        auto index = [this](float coordinate, int center) -> unsigned {
            if (!(coordinate >= -2147483648.0f && coordinate < 2147483648.0f))
                return side;
            int units = static_cast<int>(coordinate);
            if (units % 4096 == 0 && static_cast<float>(units) > coordinate)
                --units;
            const auto slot = static_cast<long long>(units >> 12) - center + side / 2;
            return slot >= 0 && slot < side ? static_cast<unsigned>(slot) : side;
        };
        const auto* slot = Get(index(x, centerX), index(y, centerY));
        return slot ? slot->pCell : nullptr;
    }
    void Set(unsigned x, unsigned y, TESObjectCELL* cell) noexcept
    {
        if (auto* slot = Get(x, y))
            slot->pCell = cell;
    }
    void Move(unsigned x, unsigned y, unsigned toX, unsigned toY) noexcept
    {
        // 004ba740 copies. GridArray::Shift clears only the vacated edge.
        if (auto* from = Get(x, y))
            Set(toX, toY, from->pCell);
    }
    void Swap(unsigned x, unsigned y, unsigned toX, unsigned toY) noexcept
    {
        auto* a = Get(x, y);
        auto* b = Get(toX, toY);
        if (a && b)
            std::swap(a->pCell, b->pCell);
    }
};

inline TESObjectCELL* PlayerStartCell(TESObjectCELL* interior, const WorldGridSlots* grid) noexcept
{
    return interior ? interior : grid ? grid->Center() : nullptr;
}
} // namespace FnvStartup
