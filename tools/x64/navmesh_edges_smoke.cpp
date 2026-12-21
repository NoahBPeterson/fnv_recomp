// Isolated Win32 checks. Only the file/world boundary is synthetic.
// The byte readers, index growth and archive converters come from the build units.
#include "NavMeshEdgeInfo.h"
#include "NavMeshDoorIndices.inl"
#include "BSFileEndian.h"
#include <cassert>
#include <cstdio>
#include <cstring>

class TESFile
{
public:
    bool bMustEndianConvert;
    bool IsEndianConversionRequired();
};

class NavMeshInfo {};
static NavMeshInfo mesh;
static unsigned resolutions, getters, lookups;
static TESFile* currentFile;

void __cdecl ResolveFormID(unsigned int* id, TESFile* file)
{
    assert(file == currentFile);
    ++resolutions;
    switch (*id) {
    case 0x80000123u: *id = 99; break;
    case 0x222u: *id = 0; break;
    case 0x333u: *id = 77; break;
    default: assert(false);
    }
}

struct MeshMap
{
    NavMeshInfo* FUN_00693d70(unsigned id)
    {
        ++lookups;
        assert(id == 99 || id == 77);
        return id == 99 ? &mesh : nullptr;
    }
};

struct World
{
    MeshMap map;
    MeshMap* GetNavMeshInfoMap() { ++getters; return &map; }
};
static World world;
static World* g_TES = &world;

#include "navmesh_edges.inl"
#include "fnv_combat_array.inl"

// Encode independently from the byte-swap routines, including unaligned fields.
static void Put(char* dst, unsigned value, unsigned width, bool big)
{
    for (unsigned i = 0; i < width; ++i)
        dst[big ? width - 1 - i : i] = static_cast<char>(value >> (8 * i));
}

static void CheckEdges(unsigned version, bool big)
{
    constexpr unsigned count = 12;
    const unsigned stride = version < 5 ? 46 : version < 9 ? 6 : 10;
    const unsigned ids[] = {0x80000123u, 0x222u, 0x333u};
    alignas(4) char data[1 + 46 * count];
    std::memset(data, 0xa5, sizeof data);
    for (unsigned i = 0; i < count; ++i) {
        char* record = data + 1 + stride * i;
        if (version < 5)
            Put(record + 8, i % 4 ? 0x1000 + i : 0, 4, big);
        if (version >= 9)
            Put(record, i % 4, 4, big);
        Put(record + (stride == 6 ? 0 : 4), ids[i % 3], 4, big);
        Put(record + stride - 2, 0x8123u + i, 2, big);
    }
    TESFile file{big};
    currentFile = &file;
    resolutions = getters = lookups = 0;
    BSSimpleArray<int> doors;
    BSSimpleArray<EdgeExtraInfo> edges;
    edges.pBuffer = edges._Allocate(count);
    edges.SimpleArrayStorage = edges.iSize = count;
    edges.InitializeItems(edges.pBuffer, count);
    for (unsigned i = 0; i < count; ++i) {
        auto& edge = edges.GetAt(i);
        assert(edge.eType == EDGE_EXTRA_INFO_TYPE_EIT_INVALID);
        assert(!edge.Portal.m_pNavMeshInfo && edge.Portal.m_usTriangleIdentifier == 0xffff);
        edge.Portal.m_pNavMeshInfo = &mesh;
    }
    LoadNavMeshEdges(edges, &file, version, data + 1, doors);
    assert(resolutions == count && getters == count + 8 && lookups == 8);
    unsigned sent = 0;
    for (unsigned i = 0; i < count; ++i) {
        const auto& edge = edges.GetAt(i);
        assert(edge.eType == (version >= 9 ? i % 4 : 0));
        assert(edge.Portal.m_pNavMeshInfo == (i % 3 ? nullptr : &mesh));
        assert(edge.Portal.m_usTriangleIdentifier == 0x8123u + i);
        if (version < 5 && i % 4) {
            assert(sent < doors.iSize && doors.pBuffer[sent] == int(i));
            ++sent;
        }
    }
    assert(doors.iSize == sent);
    assert(doors.SimpleArrayStorage == (version < 5 ? 16 : 0));

    // XNVP passes its own owner. Only the resolved ID determines the lookup.
    char direct[7];
    Put(direct + 1, ids[0], 4, big);
    Put(direct + 5, 0xabcd, 2, big);
    NavMeshInfoTriangleReference portal;
    resolutions = getters = lookups = 0;
    portal.LoadFormRef(&doors, &file, direct + 1);
    assert(resolutions == 1 && getters == 1 && lookups == 1);
    assert(portal.m_pNavMeshInfo == &mesh && portal.m_usTriangleIdentifier == 0xabcd);
}

static void CheckEndian()
{
    for (unsigned n = 0; n < 65536; ++n) {
        short pair[] = {short(n), 123};
        BSEndian_00407a90(pair);
        assert(static_cast<unsigned short>(pair[0]) == ((n >> 8) | ((n & 255) << 8)));
        assert(pair[1] == 123);
    }
    ArchiveHeader header{};
    unsigned char* bytes = reinterpret_cast<unsigned char*>(&header);
    for (unsigned i = 0; i < sizeof header; ++i)
        bytes[i] = static_cast<unsigned char>(i);
    header.ProcessState_00afd9d0();
    for (unsigned i = 0; i < sizeof header; ++i)
        assert(bytes[i] == (i < 32 ? i ^ 3u : i < 34 ? i ^ 1u : i));
    header.ProcessState_00afd9d0();
    for (unsigned i = 0; i < sizeof header; ++i)
        assert(bytes[i] == i);

    FUN_00afdb80_cls directory{};
    directory.pad00[7] = 7;
    directory.m_08 = 0x80123456;
    directory.UpdateFields_00afdb80();
    assert(directory.pad00[7] == 7 && directory.m_08 == 0x56341280);
    FUN_00afdb20_Class entry{1, 2, 0x12345678, 0x87654321};
    entry.UpdateFields_00afdb20();
    assert(entry.unk00 == 1 && entry.unk04 == 2);
    assert(entry.m_08 == 0x78563412 && entry.m_0c == 0x21436587);
}

int main()
{
    assert(FnvMemory::Initialize());
    const unsigned versions[] = {0, 4, 5, 8, 9, 10};
    for (unsigned version : versions) {
        CheckEdges(version, false);
        CheckEdges(version, true);
    }
    CheckEndian();
    std::puts("PASS: NVEX 46/6/10, XNVP, ID resolution, door growth, byte order and BSA fields");
}
