#pragma once
#include <cstdint>

namespace FnvStartup {
template<class Cell>
bool ContainsCell(Cell* const* cells, unsigned count, const Cell* cell)
{
    for (unsigned i = 0; cells && cell && i < count; ++i)
        if (cells[i] == cell)
            return true;
    return false;
}

template<class Cell, class Unload>
void PromoteInterior(Cell** cells, unsigned count, Cell* cell, Unload unload)
{
    if (!cells || !count || !cell)
        return;
    unsigned i = 0;
    while (i < count && cells[i] != cell)
        ++i;
    if (i == count)
    {
        --i;
        if (cells[i])
            unload(cells[i]);
    }
    for (; i; --i)
        cells[i] = cells[i - 1];
    cells[0] = cell;
}

template<class Cell>
Cell* PromoteExterior(Cell** cells, unsigned count, unsigned side, Cell* cell, bool visible)
{
    const std::uint64_t slots = std::uint64_t(side) * side;
    if (!cells || !cell || !slots || slots > count)
        return nullptr;
    // Hidden cells normally go behind the active square. Fill it first.
    const unsigned first = !visible && slots < count && cells[slots - 1] ? static_cast<unsigned>(slots) : 0;
    // A cell which became hidden may still be within the active square.
    for (unsigned i = 0; i < first; ++i)
        if (cells[i] == cell)
            return nullptr;
    Cell* carry = cell;
    for (unsigned i = first; i < count; ++i)
    {
        auto* previous = cells[i];
        cells[i] = carry;
        if (previous == cell)
            return nullptr;
        carry = previous;
    }
    return carry;
}

// 00454fc0 sorts only the reserve behind the active grid, excluding
// the last eviction candidate. Width is the allocated grid side.
template<class Cell>
void SortQueuedCells(Cell** cells, unsigned count, unsigned side, int x, int y)
{
    const auto slots = std::uint64_t(side) * side;
    if (!cells || !slots || slots >= count)
        return;
    const auto half = static_cast<std::int64_t>(side / 2);
    unsigned last = 0;
    for (unsigned i = static_cast<unsigned>(slots); i < count - 1 && cells[i]; ++i)
    {
        auto* cell = cells[i];
        const auto dx = std::int64_t(x) - cell->GetCellGridX();
        const auto dy = std::int64_t(y) - cell->GetCellGridY();
        if (last && dx >= -half && dx <= half && dy >= -half && dy <= half)
        {
            for (unsigned j = i; j > last; --j)
                cells[j] = cells[j - 1];
            cells[last] = cell;
            i = last + 1;
            last = 0;
        }
        else
            last = i;
    }
}
} // namespace FnvStartup
