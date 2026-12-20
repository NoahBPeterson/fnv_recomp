// Production owner: nipick.cpp. Include in a separate translation unit when
// using the pick result pool independently of scene traversal and registration.
#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiObjectNET_inline.h"
#include "MemoryManagerGlobals.h"
#include "NiNode.h"
#include "NiPick.h"
#include <memory>

FNV_NI_LAYOUT_CHECK(NiPick_record_size, sizeof(NiPick::Record), 0x44, 0x50);
FNV_NI_LAYOUT_CHECK(NiPick_record_point, offsetof(NiPick::Record, m_intersect), 0x08, 0x10);
FNV_NI_LAYOUT_CHECK(NiPick_record_distance, offsetof(NiPick::Record, m_fDistance), 0x14, 0x1c);
FNV_NI_LAYOUT_CHECK(NiPick_record_normal, offsetof(NiPick::Record, m_normal), 0x28, 0x30);
FNV_NI_LAYOUT_CHECK(NiPick_record_color, offsetof(NiPick::Record, m_color), 0x34, 0x3c);
FNV_NI_LAYOUT_CHECK(NiPick_results_count, offsetof(NiPick::Results, m_uiValidCount), 0x10, 0x18);
FNV_NI_LAYOUT_CHECK(NiPick_root, offsetof(NiPick, m_spRoot), 0x14, 0x18);
FNV_NI_LAYOUT_CHECK(NiPick_results, offsetof(NiPick, m_pickResults), 0x18, 0x20);
FNV_NI_LAYOUT_CHECK(NiPick_last, offsetof(NiPick, m_pLastAddedRecord), 0x2c, 0x40);
FNV_NI_LAYOUT_CHECK(NiPick_return_normal, offsetof(NiPick, m_bReturnNormal), 0x31, 0x49);
FNV_NI_LAYOUT_CHECK(NiPick_size, sizeof(NiPick), 0x34, 0x50);

// @fnv 0x00e98f20
NiPick::NiPick(int initialSize, int growBy)
    : m_ePickType(FIND_ALL), m_eSortType(SORT), m_eIntersectType(TRIANGLE_INTERSECT),
      m_eCoordinateType(WORLD_COORDINATES), m_bFrontOnly(true), m_bObserveAppCullFlag(false),
      m_spRoot(), m_pickResults(initialSize, growBy), m_pLastAddedRecord(nullptr),
      m_bReturnTexture(false), m_bReturnNormal(false), m_bReturnSmoothNormal(false), m_bReturnColor(false)
{}

NiPick::Results::Results(unsigned int initialSize, unsigned int growBy)
    : NiTPrimitiveArray<Record*>(initialSize, growBy), m_uiValidCount(0)
{}

// @fnv 0x00e98b40
// src: XBOX_RETAIL_PDB 0x00e98b40
// pdb: NiPick::Results::SortResults | NiPick.obj | retail, call graph, high
// pdb locals: i, pRecord0, j, pRecord1
void NiPick::Results::SortResults()
{
    for (unsigned int i = 0; i < m_uiValidCount; ++i)
    {
        Record* record = GetAt(i);
        for (unsigned int j = i + 1; j < m_uiValidCount; ++j)
        {
            Record* other = GetAt(j);
            if (other->m_fDistance < record->m_fDistance)
            {
                SetAt(j, record);
                SetAt(i, other);
                record = other;
            }
        }
    }
}

// Member order releases the pooled records before the root.
// @fnv 0x00e98fa0
NiPick::~NiPick() = default;

// The base array frees the slots. Its derived virtual deleting destructor
// (PC 0x00e98fd0) is emitted by the compiler.
// @fnv 0x00e98e90
NiPick::Results::~Results()
{
    for (unsigned int i = 0; i < m_usSize; ++i)
        delete m_pBase[i];
}

// @fnv 0x00e98be0
// src: XBOX_RETAIL_PDB 0x00e98be0
// pdb: NiPick::Results::FindClosest | NiPick.obj | retail, call graph, high
// pdb locals: pRecordClosest, uiClosest, i, pRecordTest, bTestIsCloser
void NiPick::Results::FindClosest()
{
    if (m_uiValidCount)
    {
        Record* pFirst = m_pBase[0];
        Record* pLowestPriority = m_pBase[0];
        unsigned int uiLowestIndex = 0;
        for (unsigned int i = uiLowestIndex + 1; i < m_uiValidCount; i++)
        {
            if (m_pBase[i]->m_fDistance < pLowestPriority->m_fDistance)
            {
                pLowestPriority = m_pBase[i];
                uiLowestIndex = i;
            }
        }
        SetAt(uiLowestIndex, pFirst);
        SetAt(0, pLowestPriority);
        m_uiValidCount = 1;
    }
}

void* NiPick::Record::operator new(size_t size) noexcept
{
    return g_memoryManager.Game_DoHeapAlloc(static_cast<unsigned>(size));
}

void NiPick::Record::operator delete(void* pointer) noexcept
{
    g_memoryManager.Deallocate(pointer);
}

NiPick::Record::Record(NiAVObject* object) : m_color{}
{
    SetObject(object);
}

// @fnv 0x00e98aa0
void NiPick::Record::SetObject(NiAVObject* object)
{
    m_spObject = object;
    m_spProxyParent = nullptr;
}

// @fnv 0x00e99330
NiPick::Record* NiPick::Results::AddNew(NiAVObject* object)
{
    if (m_uiValidCount < m_usSize)
    {
        Record* record = m_pBase[m_uiValidCount];
        record->SetObject(object);
        ++m_uiValidCount;
        return record;
    }

    // A90180 expands the slot array, BA3AA0 updates its two counts.
    // Keep the record owned locally until allocation of the slots succeeds.
    std::unique_ptr<Record> record(new Record(object));
    if (!record || (m_usSize == m_usMaxSize && !m_usGrowBy))
        return nullptr;
    Add(record.get());
    ++m_uiValidCount;
    return record.release();
}
