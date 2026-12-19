#pragma once
#include "fnv_tes_metadata.h"
#include <mutex>

namespace FnvTES {
// ConstructObject uses the process-wide last CELL / WRLD and a file cursor.
// A recursive lock allows nested form initialization to use this path, too.
inline std::recursive_mutex& CellReadLock()
{
    static std::recursive_mutex lock;
    return lock;
}
}

namespace FnvTES { namespace CellGroups {
constexpr auto Cell = Tag('C','E','L','L');
constexpr auto World = Tag('W','R','L','D');
constexpr auto Land = Tag('L','A','N','D');

// GRUP overlays the label and group kind on flags and FormID. Only the
// label of a cell/world children group is itself a file-local form ID.
constexpr bool ChildType(unsigned type)
{
    return (type >= 0x3a && type <= 0x40) || type == 0x42 || type == 0x43 || type == 0x69;
}

constexpr unsigned BlockKey(int x, int y, unsigned shift)
{
    // Both Windows MSVC targets use arithmetic right shift for negative cells.
    return (static_cast<unsigned>(x >> shift) << 16) | (static_cast<unsigned>(y >> shift) & 0xffffu);
}

struct Record
{
    FormRecordHeader header{};
    unsigned offset = 0, end = 0;
    bool Group(unsigned type) const { return header.form == GRUP && header.iFormID == type; }
    bool Ignored() const { return !IsContainer(header.form) && (header.flags & 0x1000) != 0; }
};

// Read only the header until a match is selected. The end of a GRUP is
// relative to its header, not its payload. Never step beyond the parent.
template<class Stream>
bool Read(Stream& stream, bool swap, unsigned offset, unsigned limit, Record& r)
{
    if (offset > limit || limit - offset < RecordBytes || !Seek(stream, offset) ||
        !ReadRecord(stream, swap, r.header) || !r.header.form)
        return false;
    r.offset = offset;
    if (r.header.form == GRUP)
        return NextGroupOffset(r.header, offset, limit, r.end);
    if (AdvanceRecord(r.header) > limit - offset - RecordBytes)
        return false;
    r.end = offset + RecordBytes + AdvanceRecord(r.header);
    return true;
}

// A CELL is either followed by its type-6 group or has no children.
// Type 8 is persistent (loaded at startup); only iterate type 9 here.
// A cached TOFT offset can point directly to the type-9 header.
template<class Stream, class Remap, class Visit>
bool WalkTemporary(Stream& stream, bool swap, unsigned size, unsigned start, unsigned cellID,
                   Remap remap, Visit visit)
{
    Record current;
    if (!Read(stream, swap, start, size, current))
        return false;
    unsigned limit = size;
    const bool fromCell = current.header.form == Cell;
    if (fromCell)
    {
        if (remap(current.header.iFormID) != cellID || current.Ignored())
            return false;
        if (current.end == size)
            return true;
        if (!Read(stream, swap, current.end, size, current))
            return false;
        if (!current.Group(6))
            return !current.Group(8) && !current.Group(9);
        if (remap(current.header.flags) != cellID)
            return false;
        limit = current.end;
        unsigned next = current.offset + RecordBytes;
        if (next == limit)
            return true;
        if (!Read(stream, swap, next, limit, current))
            return false;
        if (current.Group(8))
        {
            if (remap(current.header.flags) != cellID)
                return false;
            if (current.end == limit)
                return true;
            if (!Read(stream, swap, current.end, limit, current))
                return false;
        }
    }
    bool valid = true;
    for (;;)
    {
        // Visible-distant children are not part of the temporary stream.
        if (fromCell && current.Group(10))
            return valid && remap(current.header.flags) == cellID && current.end == limit;
        if (!current.Group(9) || remap(current.header.flags) != cellID)
            return false;
        for (unsigned next = current.offset + RecordBytes; next < current.end;)
        {
            Record child;
            if (!Read(stream, swap, next, current.end, child) || IsContainer(child.header.form))
                return false;
            if (!child.Ignored() && !visit(child))
                valid = false;
            next = child.end;
        }
        if (current.end == limit)
            return valid;
        const unsigned next = current.end;
        if (!Read(stream, swap, next, limit, current))
            return false;
        if (!fromCell && (!current.Group(9) || remap(current.header.flags) != cellID))
            return valid;
    }
}

// Fallback when a master does not provide an OFST table (also used for
// plugins). Enter only the block and sub-block containing the requested cell.
template<class Stream, class Remap, class Match>
bool FindExterior(Stream& stream, bool swap, unsigned size, unsigned worldOffset, unsigned worldID,
                  int x, int y, Remap remap, Match match, unsigned& found)
{
    Record world, children;
    if (!Read(stream, swap, worldOffset, size, world) || world.header.form != World ||
        remap(world.header.iFormID) != worldID || world.Ignored() ||
        !Read(stream, swap, world.end, size, children) || !children.Group(1) ||
        remap(children.header.flags) != worldID)
        return false;
    for (unsigned pos = children.offset + RecordBytes; pos < children.end;)
    {
        Record block;
        if (!Read(stream, swap, pos, children.end, block))
            return false;
        pos = block.end;
        if (!block.Group(4) || block.header.flags != BlockKey(x, y, 5))
            continue;
        for (unsigned sub = block.offset + RecordBytes; sub < block.end;)
        {
            Record part;
            if (!Read(stream, swap, sub, block.end, part))
                return false;
            sub = part.end;
            if (!part.Group(5) || part.header.flags != BlockKey(x, y, 3))
                continue;
            for (unsigned p = part.offset + RecordBytes; p < part.end;)
            {
                Record cell;
                if (!Read(stream, swap, p, part.end, cell))
                    return false;
                p = cell.end;
                if (cell.header.form == Cell && !(cell.header.flags & 0x1400u) && match(cell))
                {
                    found = cell.offset;
                    return true;
                }
            }
        }
    }
    return false;
}

// 004734d0: match the on-disk type and remapped ID. Do not decompress
// unrelated records merely to search their headers. Avoid unbounded
// recursion on malformed or deeply nested group headers.
template<class Stream, class Remap>
bool FindRecord(Stream& stream, bool swap, unsigned size, unsigned tag, unsigned id, Remap remap,
                unsigned& found)
{
    std::vector<unsigned> ends;
    unsigned pos = 0;
    while (pos < size)
    {
        while (!ends.empty() && pos == ends.back())
            ends.pop_back();
        Record r;
        if (!Read(stream, swap, pos, ends.empty() ? size : ends.back(), r))
            return false;
        if (r.header.form == GRUP)
        {
            if (r.Group(0) && (tag == Cell || tag == World) &&
                r.header.flags != World && r.header.flags != tag)
                pos = r.end;
            else
            {
                ends.push_back(r.end);
                pos += RecordBytes;
            }
            continue;
        }
        if (!r.Ignored() && r.header.form == tag && remap(r.header.iFormID) == id)
        {
            found = pos;
            return true;
        }
        pos = r.end;
    }
    return false;
}
} } // namespace FnvTES::CellGroups
