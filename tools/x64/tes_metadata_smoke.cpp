// Read-only smoke for the same TES4 reader and stream used by TESFile::ReadTESInfo.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "MemoryManagerGlobals.h"
#include "fnv_native_allocator.h"
#include "fnv_tes_metadata.h"
#include "fnv_land_surface.h"
#include "fnv_cell_groups.h"
#include "fnv_native_tes_cell_record.h"
#include "fnv_native_tes_reference_record.h"
#include "TESIdleForm.h"  // Includes the same staged IDLE decoder the game uses.
#include "fnv_native_tes_payload.h"
#include "fnv_native_binary_stream.inl"
#include "fnv_native_file_streams.inl"

namespace {
bool CheckDeferredBoundaries()
{
    using namespace FnvTES;
    namespace Groups = FnvTES::CellGroups;
    constexpr unsigned n = RecordBytes, cell = 0x01000801u;
    struct Headers
    {
        FormRecordHeader records[8]{};
        unsigned position = 0;
        void Seek(int step, int from)
        {
            position = (from == SEEK_SET ? 0u : position) + static_cast<unsigned>(step);
        }
        unsigned GetFilePosition() const { return position; }
        unsigned ReadRawData(void* data, unsigned bytes)
        {
            if (position > sizeof records || bytes > sizeof records - position)
                return 0;
            std::memcpy(data, reinterpret_cast<const unsigned char*>(records) + position, bytes);
            position += bytes;
            return bytes;
        }
    } stream;
    auto& r = stream.records;
    r[0] = {Groups::Cell, 0, 0, cell};
    r[1] = {GRUP, 7*n, cell, 6};
    r[2] = {GRUP, n, cell, 8};
    r[3] = {GRUP, 2*n, cell, 9};
    r[4] = {Groups::Land, 0, 0, 0x01000802u};
    r[5] = {GRUP, 2*n, cell, 9};
    r[6] = {Tag('R','E','F','R'), 0, 0x1000, 0x01000803u};
    r[7] = {GRUP, n, cell, 10};
    const auto map = [](unsigned id) { return MapFormId(id, 5); };
    unsigned visits = 0;
    const auto walk = [&](unsigned start, bool accept) {
        visits = 0;
        return Groups::WalkTemporary(stream, false, 8*n, start, map(cell), map,
            [&](const Groups::Record& child) { ++visits; return accept && child.offset == 4*n; });
    };
    if (!walk(0, true) || visits != 1 || !walk(3*n, true) || visits != 1 ||
        walk(0, false) || visits != 1)
        return false;
    r[7].flags = cell + 1;
    if (walk(0, true)) // A parent ending at EOF still owns its final subgroup.
        return false;
    r[7].flags = cell;
    r[4].length = 1; // The payload would spill into the next group.
    if (walk(0, true) || visits)
        return false;
    r[4].length = 0;
    r[3].length = 0xffffffffu;
    if (walk(0, true) || visits)
        return false;
    r[3].length = n - 1;
    unsigned found = 0;
    return !walk(0, true) && !visits &&
        !Groups::FindRecord(stream, false, 8*n, Groups::Land, map(r[4].iFormID), map, found);
}

bool VerifyRetailRecords(BSFile& file)
{
    FormRecordHeader record{};
    unsigned tag, length;
    char editorId[64]{};
    if (!FnvTES::Seek(file, 0x36) || !FnvTES::ReadRecord(file, false, record) ||
        record.form != FnvTES::GRUP || FnvTES::AdvanceRecord(record) != 0 ||
        !FnvTES::ReadRecord(file, false, record) || record.form != FnvTES::Tag('G', 'M', 'S', 'T') ||
        record.iFormID != 0x0017b37cu || !FnvTES::ReadChunk(file, false, tag, length) ||
        tag != FnvTES::Tag('E', 'D', 'I', 'D') || length != 23 ||
        file.ReadRawData(editorId, length) != length || std::strcmp(editorId, "sPoisonNoWeaponMessage"))
        return false;

    if (!FnvTES::Seek(file, 0x86eebe) || !FnvTES::ReadRecord(file, false, record) ||
        record.form != FnvTES::Tag('N', 'P', 'C', '_') || !(record.flags & FnvTES::Compressed) ||
        record.length != 233)
        return false;
    unsigned char payload[233], plain[819];
    if (file.ReadRawData(payload, sizeof payload) != sizeof payload ||
        FnvTES::ReadInteger(payload, 4, false) != sizeof plain ||
        !FnvTES::InflateRecord(payload + 4, sizeof payload - 4, plain, sizeof plain) ||
        FnvTES::ReadInteger(plain, 4, false) != FnvTES::Tag('E', 'D', 'I', 'D') ||
        FnvTES::ReadInteger(plain + 4, 2, false) != 28 ||
        std::memcmp(plain + 6, "VHDLegionODeckHeavyTroopers", 28) != 0)
        return false;
    // A trailer mismatch must fail even though retail zlib skips that check.
    payload[sizeof payload - 1] ^= 1;
    if (FnvTES::InflateRecord(payload + 4, sizeof payload - 4, plain, sizeof plain))
        return false;
    std::puts("FalloutNV.esm: verified GMST and compressed NPC_ editor IDs");
    return true;
}

struct StartupCells
{
    unsigned interiors = 0;
    unsigned exteriors = 0;
    unsigned shortCoordinates = 0;
};

bool ReadPayload(BSFile& file, const FormRecordHeader& record, std::vector<unsigned char>& payload)
{
    payload.resize(record.length);
    if (file.ReadRawData(payload.data(), record.length) != record.length)
        return false;
    if (record.flags & FnvTES::Compressed)
    {
        if (payload.size() < 10)
            return false;
        const auto length = static_cast<unsigned>(FnvTES::ReadInteger(payload.data(), 4, false));
        if (!length || length > (payload.size() - 4) * std::uint64_t{1032})
            return false;
        std::vector<unsigned char> plain(static_cast<size_t>(length));
        if (!FnvTES::InflateRecord(payload.data() + 4, record.length - 4, plain.data(), length))
            return false;
        payload.swap(plain);
    }
    return true;
}

struct ExpectedCells
{
    unsigned cells, groups, children;
    unsigned world, id, offset;
    int x, y;
};

bool CheckCellIndex(BSFile& file, const ExpectedCells& expected, unsigned fileIndex)
{
    using namespace FnvTES;
    namespace Groups = FnvTES::CellGroups;
    // Load DLC at non-default positions. GRUP labels are file-local while
    // the form IDs used by the game are already remapped.
    const auto map = [fileIndex](unsigned id) {
        return MapFormId(id, (id >> 24) ? fileIndex : 0u);
    };
    const auto size = file.GetSize();
    unsigned world = 0, cell = 0, byGrid = 0;
    if (!Groups::FindRecord(file, false, size, Groups::World, map(expected.world), map, world) ||
        !Groups::FindRecord(file, false, size, Groups::Cell, map(expected.id), map, cell) ||
        cell != expected.offset)
        return false;
    auto match = [&](const Groups::Record& r) {
        std::vector<unsigned char> payload;
        if (!Seek(file, r.offset + RecordBytes) || !ReadPayload(file, r.header, payload))
            return false;
        for (size_t p = 0; payload.size() - p >= ChunkBytes;)
        {
            const auto tag = ReadInteger(payload.data() + p, 4, false);
            const auto bytes = static_cast<unsigned>(ReadInteger(payload.data() + p + 4, 2, false));
            p += ChunkBytes;
            if (bytes > payload.size() - p)
                return false;
            if (tag == Tag('X','C','L','C'))
            {
                int x, y;
                unsigned flags;
                return CellRecord::DecodeExterior(payload.data() + p, bytes, false, x, y, flags) &&
                       x == expected.x && y == expected.y;
            }
            p += bytes;
        }
        return false;
    };
    if (!Groups::FindExterior(file, false, size, world, map(expected.world), expected.x, expected.y,
                              map, match, byGrid) || byGrid != cell)
        return false;
    unsigned cells = 0, groups = 0, children = 0, direct = 0;
    std::uint64_t sum = 0, directSum = 0;
    for (unsigned offset = 0; offset < size;)
    {
        Groups::Record r;
        if (!Groups::Read(file, false, offset, size, r))
            return false;
        if (r.header.form == Groups::Cell || r.Group(9))
        {
            const bool fromCell = r.header.form == Groups::Cell;
            const auto id = map(fromCell ? r.header.iFormID : r.header.flags);
            ++(fromCell ? cells : groups);
            const auto visit = [&](const Groups::Record& child) {
                ++(fromCell ? children : direct);
                (fromCell ? sum : directSum) += child.offset;
                return child.header.form != Groups::Cell && child.header.form != Groups::World;
            };
            if (!Groups::WalkTemporary(file, false, size, offset, id, map, visit))
            {
                std::fprintf(stderr, "Cell group %08X at %08X failed\n", id, offset);
                return false;
            }
        }
        offset += RecordBytes + AdvanceRecord(r.header);
    }
    std::printf("Deferred: %u cells, %u groups, %u temporary records, grid (%d, %d) -> %08X\n",
                cells, groups, children, expected.x, expected.y, map(expected.id));
    return cells == expected.cells && groups == expected.groups && children == expected.children &&
           direct == children && sum == directSum;
}

struct ExpectedLand
{
    unsigned records, fields;
    std::int64_t sum;
    unsigned colors, weights;
    std::uint64_t indices, textures;
};

bool CheckLandChunks(const std::vector<unsigned char>& payload, ExpectedLand& actual)
{
    using namespace FnvTES;
    auto surface = std::make_unique<LandSurface>();
    LandReader reader(surface.get());
    for (size_t pos = 0; pos < payload.size();)
    {
        if (payload.size() - pos < ChunkBytes)
            return false;
        const auto tag = static_cast<unsigned>(ReadInteger(payload.data() + pos, 4, false));
        const auto size = static_cast<unsigned>(ReadInteger(payload.data() + pos + 4, 2, false));
        pos += ChunkBytes;
        if (!tag || tag == XXXX || size > payload.size() - pos ||
            !reader.Add(tag, payload.data() + pos, size, false))
            return false;
        pos += size;
    }
    if (!reader.Finish(-1, 2, -2048) || (reader.flags & 8))
        return false;
    if (reader.heights)
    {
        const auto& field = *reader.heights;
        float center = 0;
        if (!field.Sample(2048, 2048, center) || center < field.low || center > field.high)
            return false;
        actual.sum += static_cast<std::int64_t>(field.low) + static_cast<std::int64_t>(field.high)
                    + static_cast<std::int64_t>(center);
        ++actual.fields;
    }
    if (surface->blocks[0].colors[0].a == 1)
        ++actual.colors;
    for (const auto& b : surface->blocks)
    {
        actual.textures += b.base.id;
        for (const auto& layer : b.paint)
            actual.textures += layer.id;
        for (unsigned i = 0; i < LandSurface::Count; ++i)
        {
            const auto& n = b.normals[i];
            if (std::fabs(n.x*n.x + n.y*n.y + n.z*n.z - 1) > 0.00001f)
                return false;
            const auto& p = b.positions[i];
            float z = -2048;
            if ((reader.heights && !reader.heights->Sample(p.x + 2048, p.y + 2048, z)) ||
                p.z + surface->origin.z != z)
                return false;
            for (unsigned j = 0; j < LandSurface::Layers; ++j)
            {
                const float w = b.weights[i][j];
                if (w < 0 || w > 1 || (w && !b.paint[j].present))
                    return false;
                if (w)
                {
                    ++actual.weights;
                    actual.indices += i;
                }
            }
        }
    }
    return true;
}

// Unlike the startup scan, enter deferred groups too. An independent pass over
// the stock files supplies the sums of minimum, maximum and center elevation.
bool VerifyLandRecords(BSFile& file, const ExpectedLand& expected, bool baseMaster)
{
    using namespace FnvTES;
    const auto size = file.GetSize();
    unsigned rejected = 0;
    ExpectedLand actual{};
    std::vector<unsigned char> payload;
    for (unsigned offset = 0; offset < size;)
    {
        FormRecordHeader record{};
        if (size - offset < RecordBytes || !Seek(file, offset) || !ReadRecord(file, false, record) ||
            AdvanceRecord(record) > size - offset - RecordBytes)
            return false;
        offset += RecordBytes + AdvanceRecord(record);
        if (record.form != Tag('L', 'A', 'N', 'D'))
            continue;
        ++actual.records;
        const bool read = ReadPayload(file, record, payload);
        // One stock compressed block has an invalid Adler trailer. Require
        // rejection of these exact bytes; no other decode failure is expected.
        if (baseMaster && record.iFormID == 0x00150fc0 && record.length == 4088 &&
            payload.size() == record.length && crc32(0, payload.data(), record.length) == 0x843310e1u)
        {
            if (read || rejected)
                return false;
            ++rejected;
            continue;
        }
        if (!read || !CheckLandChunks(payload, actual))
        {
            std::fprintf(stderr, "LAND %08X failed to decode\n", record.iFormID);
            return false;
        }
    }
    std::printf("LAND: %u records, %u height fields, %u rejected, height sum %lld, %u colors, %u weights\n",
                actual.records, actual.fields, rejected, static_cast<long long>(actual.sum),
                actual.colors, actual.weights);
    return actual.records == expected.records && actual.fields + rejected == expected.fields &&
           actual.sum == expected.sum - (rejected ? 9504 + 14624 + 10864 : 0) &&
           actual.colors == expected.colors && actual.weights == expected.weights &&
           actual.indices == expected.indices && actual.textures == expected.textures;
}

struct IdleCounts {
    unsigned shortData = 0, fullData = 0, parents = 0, previous = 0;
};

bool VerifyIdleRecord(BSFile& file, const FormRecordHeader& record, IdleCounts& counts)
{
    using namespace FnvTES;
    std::vector<unsigned char> payload;
    if (!ReadPayload(file, record, payload))
        return false;
    bool hasLinks = false, hasData = false;
    for (size_t offset = 0; offset < payload.size();)
    {
        if (payload.size() - offset < ChunkBytes)
            return false;
        const auto* chunk = payload.data() + offset;
        const auto tag = ReadInteger(chunk, 4, false);
        const auto size = static_cast<unsigned>(ReadInteger(chunk + 4, 2, false));
        offset += ChunkBytes;
        if (size > payload.size() - offset || tag == XXXX)
            return false;
        const auto* bytes = payload.data() + offset;
        if (tag == Tag('A', 'N', 'A', 'M'))
        {
            IdleRecord::Links links{};
            if (hasLinks || !IdleRecord::DecodeLinks(bytes, size, false, links) ||
                links.parent == record.iFormID || links.previous == record.iFormID)
                return false;
            hasLinks = true;
            counts.parents += links.parent != 0;
            counts.previous += links.previous != 0;
        }
        if (tag == Tag('D', 'A', 'T', 'A'))
        {
            IdleAnimationData data{};
            data.m_ucIdleFlags = 0xff;
            if (hasData || !IdleRecord::DecodeData(bytes, size, false, data) ||
                data.m_usReplayDelay != ReadInteger(bytes + 4, 2, false) ||
                data.m_ucIdleFlags != (size == 8 ? bytes[6] : 0))
                return false;
            hasData = true;
            ++(size == 6 ? counts.shortData : counts.fullData);
        }
        offset += size;
    }
    return hasData && hasLinks;
}

bool VerifyCellRecord(BSFile& file, const FormRecordHeader& record, unsigned recordOffset, StartupCells& counts)
{
    namespace CellRecord = FnvTES::CellRecord;
    std::vector<unsigned char> payload;
    if (!ReadPayload(file, record, payload))
        return false;
    unsigned char flags = 0;
    bool sawFlags = false, sawLighting = false, sawCoordinates = false;
    for (size_t offset = 0; offset < payload.size();)
    {
        const auto* bytes = payload.data() + offset;
        if (payload.size() - offset < FnvTES::ChunkBytes)
            return false;
        const auto tag = FnvTES::ReadInteger(bytes, 4, false);
        const auto length = static_cast<unsigned>(FnvTES::ReadInteger(bytes + 4, 2, false));
        offset += FnvTES::ChunkBytes;
        if (length > payload.size() - offset || tag == FnvTES::XXXX)
            return false;
        bytes += FnvTES::ChunkBytes;
        switch (tag)
        {
        case FnvTES::Tag('D', 'A', 'T', 'A'):
            if (sawFlags || !CellRecord::DecodeFlags(bytes, length, false, flags))
                return false;
            sawFlags = true;
            break;
        case FnvTES::Tag('X', 'C', 'L', 'C'): {
            int x, y;
            unsigned cellFlags = ~0u;
            if (!sawFlags || (flags & 1) || sawCoordinates ||
                !CellRecord::DecodeExterior(bytes, length, false, x, y, cellFlags))
                return false;
            if (length == 8)
            {
                ++counts.shortCoordinates;
                if (cellFlags || x || y)
                    return false;
            }
            if (record.iFormID == 0xff571 && recordOffset == 0x19e2f63 && cellFlags != 0x0d8ea100)
                return false;
            sawCoordinates = true;
            break;
        }
        case FnvTES::Tag('X', 'C', 'L', 'L'): {
            std::uint32_t lighting[CellRecord::LightingStorageBytes / 4]{};
            lighting[CellRecord::LightingBytes / 4] = recordOffset;
            if (!sawFlags || !(flags & 1) || sawLighting || length != CellRecord::LightingBytes ||
                !CellRecord::DecodeLighting(bytes, length, false, lighting) ||
                lighting[CellRecord::LightingBytes / 4] != recordOffset)
                return false;
            if (record.iFormID == 0x1206d8 && recordOffset == 0xdbfa16 &&
                (lighting[0] != 0x00404e57 || lighting[7] != 0x3f800000 || lighting[9] != 0x3f333333))
                return false;
            sawLighting = true;
            break;
        }
        }
        offset += length;
    }
    if (!sawFlags || ((flags & 1) ? !sawLighting : !sawCoordinates))
        return false;
    if (flags & 1)
        ++counts.interiors;
    else
        ++counts.exteriors;
    return true;
}

int PlacedRecordIndex(unsigned tag)
{
    constexpr unsigned tags[] = {FnvTES::Tag('R', 'E', 'F', 'R'), FnvTES::Tag('A', 'C', 'H', 'R'),
        FnvTES::Tag('A', 'C', 'R', 'E'), FnvTES::Tag('P', 'G', 'R', 'E')};
    for (int i = 0; i != 4; ++i)
        if (tag == tags[i])
            return i;
    return -1;
}

bool VerifyPlacedRecord(BSFile& file, const FormRecordHeader& record, unsigned recordOffset)
{
    std::vector<unsigned char> payload;
    if (!ReadPayload(file, record, payload))
        return false;
    unsigned base = 0;
    bool sawTransform = false;
    float position[3], rotation[3];
    for (size_t offset = 0; offset < payload.size();)
    {
        if (payload.size() - offset < FnvTES::ChunkBytes)
            return false;
        const auto* bytes = payload.data() + offset;
        const auto tag = FnvTES::ReadInteger(bytes, 4, false);
        const auto length = static_cast<unsigned>(FnvTES::ReadInteger(bytes + 4, 2, false));
        offset += FnvTES::ChunkBytes;
        if (length > payload.size() - offset || tag == FnvTES::XXXX)
            return false;
        bytes += FnvTES::ChunkBytes;
        if (tag == FnvTES::Tag('N', 'A', 'M', 'E'))
        {
            if (base || length != 4)
                return false;
            base = static_cast<unsigned>(FnvTES::ReadInteger(bytes, 4, false));
        }
        else if (tag == FnvTES::Tag('D', 'A', 'T', 'A'))
        {
            if (sawTransform || !FnvTES::ReferenceRecord::DecodeTransform(bytes, length, false, position, rotation))
                return false;
            sawTransform = true;
        }
        else if (tag == FnvTES::Tag('X', 'S', 'C', 'L') && length != 4)
            return false;
        offset += length;
    }
    if (!base || !sawTransform)
        return false;
    for (int i = 0; i != 3; ++i)
        if (!std::isfinite(position[i]) || !std::isfinite(rotation[i]))
            return false;
    if (record.iFormID == 0x157c5b && recordOffset == 0xdbfcdb)
        return base == 0x157c89 && position[0] > 6000.0f && position[1] > 300.0f && rotation[0] == 0.0f;
    return true;
}

bool VerifyMasterGroupSelection(BSFile& file, unsigned expectedWorlds, unsigned expectedSkips, StartupCells expectedCells,
                                const unsigned (&expectedRefs)[4], IdleCounts& idles)
{
    constexpr auto world = FnvTES::Tag('W', 'R', 'L', 'D');
    constexpr auto cell = FnvTES::Tag('C', 'E', 'L', 'L');
    const auto fileSize = file.GetSize();
    unsigned offset = 0;
    unsigned worlds = 0;
    unsigned skippedGroups = 0;
    StartupCells cells;
    unsigned references[4]{};
    while (offset < fileSize)
    {
        FormRecordHeader record{};
        if (fileSize - offset < FnvTES::RecordBytes || !FnvTES::Seek(file, offset) ||
            !FnvTES::ReadRecord(file, false, record))
            return false;
        if (record.form == FnvTES::GRUP && !FnvTES::FormGroupLoadsAtStartup(record, true))
        {
            unsigned next = 0;
            if (!FnvTES::FormGroupLoadsAtStartup(record, false) ||
                !FnvTES::NextGroupOffset(record, offset, fileSize, next))
                return false;
            offset = next;
            ++skippedGroups;
        }
        else
        {
            const auto payload = FnvTES::AdvanceRecord(record);
            if (payload > fileSize - offset - FnvTES::RecordBytes)
                return false;
            if (record.form == cell && !VerifyCellRecord(file, record, offset, cells))
            {
                std::fprintf(stderr, "CELL %08X at %08X failed to decode\n", record.iFormID, offset);
                return false;
            }
            if (record.form == FnvTES::Tag('I', 'D', 'L', 'E') && !VerifyIdleRecord(file, record, idles))
                return false;
            const int type = PlacedRecordIndex(record.form);
            if (type >= 0)
            {
                if (!VerifyPlacedRecord(file, record, offset))
                {
                    std::fprintf(stderr, "Placed record %08X at %08X failed to decode\n", record.iFormID, offset);
                    return false;
                }
                ++references[type];
            }
            offset += FnvTES::RecordBytes + payload;
            worlds += record.form == world;
        }
    }
    if (worlds != expectedWorlds || skippedGroups != expectedSkips || cells.interiors != expectedCells.interiors ||
        cells.exteriors != expectedCells.exteriors || cells.shortCoordinates != expectedCells.shortCoordinates ||
        std::memcmp(references, expectedRefs, sizeof references) != 0)
        return false;
    std::printf("Startup scan: %u WRLD, %u interior CELL, %u exterior CELL (%u short XCLC), %u deferred group spans\n",
                worlds, cells.interiors, cells.exteriors, cells.shortCoordinates, skippedGroups);
    std::printf("Placed record transforms: %u REFR, %u ACHR, %u ACRE, %u PGRE\n",
                references[0], references[1], references[2], references[3]);
    return true;
}
}

int main(int argc, char** argv)
{
    if (argc != 2 || !FnvMemory::Initialize())
        return 2;
    if (!CheckDeferredBoundaries())
        return 3;
    std::puts("Deferred groups: remapping, ignored records, rejected visits and malformed bounds passed");
    const unsigned char bytes[] = {1, 2, 3, 4, 5, 6, 7, 8};
    IdleAnimationData idle{};
    FnvTES::IdleRecord::Links links{};
    if (FnvTES::IdleRecord::DecodeData(bytes, 7, false, idle) ||
        FnvTES::IdleRecord::DecodeData(bytes, 9, false, idle) ||
        FnvTES::IdleRecord::DecodeLinks(bytes, 4, false, links) ||
        FnvTES::IdleRecord::DecodeLinks(bytes, 16, false, links) ||
        !FnvTES::IdleRecord::DecodeLinks(bytes, 8, true, links) ||
        links.parent != 0x01020304 || links.previous != 0x05060708 ||
        !FnvTES::IdleRecord::DecodeData(bytes, 6, true, idle) ||
        idle.m_usReplayDelay != 0x0506 || idle.m_ucIdleFlags)
        return 1;
    const char* files[] = {"FalloutNV.esm", "DeadMoney.esm", "LonesomeRoad.esm"};
    const unsigned records[] = {542016, 42617, 45420};
    const unsigned worlds[] = {14, 11, 10};
    const unsigned skippedGroups[] = {471, 58, 51};
    const ExpectedCells deferred[] = {
        {30497, 29854, 333031, 0x31e12, 0x69b81, 0x19de14e, -3, -10},
        {738, 583, 31109, 0x01000bac, 0x01000bae, 0x3dcb0f, -3, -1},
        {4999, 4835, 24514, 0xda726, 0xe1b73, 0x233360, -22, -26},
    };
    const ExpectedLand land[] = {
        {29363, 28956, 648425256, 22300, 5952415, 857317492, 26020492626ull},
        {227, 189, 583816, 132, 13259, 1873712, 2925138455ull},
        {4683, 4644, 144807072, 3923, 231690, 33712375, 610895872},
    };
    const StartupCells cells[] = {{388, 13, 1}, {27, 8, 0}, {18, 8, 0}};
    const unsigned references[][4] = {{11413, 3056, 890, 13}, {1244, 23, 149, 0}, {836, 88, 65, 0}};
    for (unsigned i = 0; i != 3; ++i)
    {
        char path[MAX_PATH];
        const int length = std::snprintf(path, sizeof path, "%s\\%s", argv[1], files[i]);
        if (length <= 0 || length >= MAX_PATH)
            return 2;
        BSFile file(path, NiFile::READ_ONLY, 10240, false);
        FnvTES::Metadata metadata;
        if (!file.Open(true, false) || !FnvTES::ReadMetadata(file, file.GetSize(), metadata) ||
            metadata.bigEndian || !metadata.grouped || !(metadata.record.flags & 1) ||
            metadata.header.m_uiFileRecordTotal != records[i] ||
            metadata.masterNames.size() != (i == 0 ? 0u : 1u) ||
            metadata.masterSizes.size() != metadata.masterNames.size() || metadata.creator.empty())
        {
            std::fprintf(stderr, "TES4 metadata failed for %s\n", files[i]);
            return 1;
        }
        if (i != 0 && (metadata.masterNames[0] != files[0] || metadata.masterSizes[0] != 0))
            return 1;
        FnvTES::Metadata repeat;
        if (!FnvTES::ReadMetadata(file, file.GetSize(), repeat) || repeat.masterNames != metadata.masterNames)
            return 1;
        if (i == 0 && !VerifyRetailRecords(file))
            return 1;
        if (!CheckCellIndex(file, deferred[i], i + 3) || !VerifyLandRecords(file, land[i], i == 0))
            return 1;
        IdleCounts idles;
        const unsigned full[] = {748, 27, 28};
        if (!VerifyMasterGroupSelection(file, worlds[i], skippedGroups[i], cells[i], references[i], idles) ||
            idles.shortData != (i ? 0u : 849u) || idles.fullData != full[i] ||
            (!i && (idles.parents != 1085 || idles.previous != 835)))
            return 1;
        std::printf("IDLE: %u short, %u full; %u parents, %u previous\n",
                    idles.shortData, idles.fullData, idles.parents, idles.previous);
        std::printf("%s: version %.2f, %u records, %u dependencies\n",
                    files[i], static_cast<double>(metadata.header.m_fRecordValue),
                    metadata.header.m_uiFileRecordTotal, static_cast<unsigned>(metadata.masterNames.size()));
    }
    return 0;
}
