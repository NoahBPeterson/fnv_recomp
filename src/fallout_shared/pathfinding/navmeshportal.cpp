
#include "../../../include/NavMeshEdgeInfo.h"
#include "../../../include/TESFile.h"
#include "../../../include/TESWorldInstance.h"
#include "../../../include/NavMeshInfoMap.h"
#include <cstring>

void __cdecl ResolveFormID(unsigned int* id, TESFile* file);
#include "../../../include/BSFileEndian.h"

// @fnv 0x0069dfd0
// The first argument is passed by both NVEX and XNVP but the PC routine
// always consults the current world's navmesh map after form-ID resolution.
void NavMeshInfoTriangleReference::LoadFormRef(void*, TESFile* file, const char* bytes)
{
    int raw;
    std::memcpy(&raw, bytes, sizeof(raw));
    if (file->IsEndianConversionRequired())
        BSEndian_00401080(&raw);
    unsigned int id = static_cast<unsigned int>(raw);
    ResolveFormID(&id, file);
    m_pNavMeshInfo = id ? g_TES->GetNavMeshInfoMap()->FUN_00693d70(id) : nullptr;

    short triangle;
    std::memcpy(&triangle, bytes + 4, sizeof(triangle));
    if (file->IsEndianConversionRequired())
        BSEndian_00407a90(&triangle);
    m_usTriangleIdentifier = static_cast<unsigned short>(triangle);
}
