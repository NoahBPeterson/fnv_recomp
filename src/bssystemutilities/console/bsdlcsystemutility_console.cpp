// PC downloadable content enumeration and marketplace access.

#include <new>
#include "../../../include/BSSystemUtility.h"
#include "../../../include/BSSimpleList.h"
#include "../../../include/MemoryManager.h"

#include "fnv_native_content.h"

extern MemoryManager g_memoryManager;

struct S
{
    bool InvokeCallback(int, void(__cdecl*)(int, int, int), int);
};
// @fnv 0x00af28d0
bool S::InvokeCallback(int aiUnused, void(__cdecl* b)(int, int, int), int aiValue)
{
    b(0, 0, aiValue);
    return true;
}

namespace fnv_00af2940 {
struct FUN_00af2940_shell : public DownloadableContentManager
{
    unsigned int AddInstalledDlcPackages(unsigned int, unsigned int);
};

class ISteamApps
{
  public:
    virtual bool v00();
    virtual bool v04();
    virtual bool v08();
    virtual bool v0c();
    virtual bool v10();
    virtual bool v14();
    virtual bool v18();
    virtual bool BIsDlcInstalled(unsigned int);
};
extern "C" __declspec(dllimport) ISteamApps* __cdecl SteamApps();
struct DLCEntry_00af2940
{
    unsigned int appId;
    unsigned int name;
};
// 0x011accb8: the PC package table contains only the sentinel.
DLCEntry_00af2940 DAT_011accb8[] = {{~0u, 0}};

// @fnv 0x00af2940
// pdb: BSDLCSystemUtility::LoadDLC | BSDLCSystemUtility_Xenon.obj | retail, call graph, medium
// pdb params: anPlayerIndex, anDevice
// pdb locals: hFiles, rv, MAX_CONTENT_PACKAGES, space, num, packages, ok, DOWNLOADED_CONTENT_PATH, rootEnd, rootSz, root, i, list, package
unsigned int FUN_00af2940_shell::AddInstalledDlcPackages(unsigned int anPlayerIndex, unsigned int anDevice)
{
    UnloadDLC(true);
    unsigned int uiInstalledCount = 0;
    if (!SteamApps())
        return 0;
    using Node = BSSimpleList<ContentMountRecord*>;
    Node* tail = &m_kContentEntries;
    for (const auto& entry : DAT_011accb8)
    {
        if (entry.appId == ~0u)
            break;
        if (!SteamApps()->BIsDlcInstalled(entry.appId))
            continue;
        void* package = g_memoryManager.Allocate(sizeof(ContentMountRecord));
        if (!package)
            break;
        // 0x00af25b0 reuses the embedded head, then appends heap nodes.
        if (tail->m_item)
        {
            void* node = g_memoryManager.Allocate(sizeof(Node));
            if (!node)
            {
                g_memoryManager.Deallocate(package);
                break;
            }
            tail->m_pkNext = new (node) Node;
            tail = tail->m_pkNext;
        }
        tail->m_item = new (package) ContentMountRecord(entry.name);
        ++uiInstalledCount;
    }
    return uiInstalledCount;
}
}  // namespace fnv_00af2940

extern "C" __declspec(dllimport) void* __cdecl SteamFriends();
extern "C" __declspec(dllimport) void* __cdecl SteamUtils();

struct SteamUtilsObj
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual int v9();
};

struct SteamFriendsObj
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual int v22(int);
};

struct FUN_00af28f0_cls
{
    int BSDLCSystemUtility_ShowMarketplace(int anPlayerIndex);
};

// If both SteamFriends and SteamUtils are available, returns the friends interface's v22 called with the utils interface's v9 value.
// @fnv 0x00af28f0
// src: COMMUNITY 0x00af28f0
// pdb: BSDLCSystemUtility::ShowMarketplace | BSDLCSystemUtility_Xenon.obj | debug, upstream name already matches, high
// pdb params: anPlayerIndex
// pdb locals: result
int FUN_00af28f0_cls::BSDLCSystemUtility_ShowMarketplace(int anPlayerIndex)
{
    if (SteamFriends() != 0)
    {
        if (SteamUtils() != 0)
        {
            return ((SteamFriendsObj*)SteamFriends())->v22(((SteamUtilsObj*)SteamUtils())->v9());
        }
    }
}
