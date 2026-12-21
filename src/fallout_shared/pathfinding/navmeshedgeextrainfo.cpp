#include "navmeshedgeextrainfo_decls.h"
#include "../../../include/TESWorldInstance.h"

// @fnv 0x00694de0
template <>
BSSimpleArray<int>::BSSimpleArray() : pBuffer(nullptr), iSize(0), SimpleArrayStorage(0)
{}

// @fnv 0x0069d240
void EdgeExtraInfo::LoadV5(TESFile* file, const char* bytes)
{
    eType = EDGE_EXTRA_INFO_TYPE_EIT_PORTAL;
    Portal.LoadFormRef(g_TES->GetNavMeshInfoMap(), file, bytes);
}
