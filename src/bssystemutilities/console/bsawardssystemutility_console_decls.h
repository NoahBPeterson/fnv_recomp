#ifndef FNV_BSAWARDSSYSTEMUTILITY_CONSOLE_DECLS_H
#define FNV_BSAWARDSSYSTEMUTILITY_CONSOLE_DECLS_H


#include <stddef.h>
#include <stdio.h>
#include "MemoryManager.h"

extern MemoryManager g_memoryManager;
#include "fnv_native_content.h"

class IdleSystem
{
  public:
    BSSimpleList<unsigned char*> m_kNode;

    IdleSystem();
    ~IdleSystem();
    void Idle();
    static void BSAwardsSystemUtility_Destroy();
    static void Startup();
    static IdleSystem& GetRandomGenerator();
    static bool Initialize();
    static __forceinline void* operator new(size_t size)
    {
        return g_memoryManager.Allocate(size);
    }
    static __forceinline void operator delete(void* pointer)
    {
        g_memoryManager.Deallocate(pointer);
    }
};

static_assert(sizeof(DownloadableContentManager) == (sizeof(void*) == 4 ? 36 : 72), "DLC manager layout");
static_assert(sizeof(IdleSystem) == 2 * sizeof(void*), "awards list layout");

extern IdleSystem* DAT_011f7178;

template<> bool BSSimpleList<unsigned char*>::IsEmpty();
template<> BSSimpleList<unsigned char*>::BSSimpleList();
template<> BSSimpleList<unsigned char*>::~BSSimpleList();
template<> void BSSimpleList<unsigned char*>::RemoveAll();
class SteamUserStats
{
  public:
    virtual void vfn_00();
    virtual void vfn_04();
    virtual void vfn_08();
    virtual void vfn_0c();
    virtual void vfn_10();
    virtual void vfn_14();
    virtual void vfn_18();
    virtual bool SetAchievement(const char*);
    virtual void vfn_20();
    virtual void vfn_24();
    virtual bool StoreStats();
};
extern "C" __declspec(dllimport) SteamUserStats* __cdecl SteamUserStatsAccessor();
struct AwardData
{
    int id;
    static __forceinline void operator delete(void* pointer)
    {
        int padding[3];
        g_memoryManager.Deallocate(pointer);
    }
};
int Warning(const char*, ...);
namespace std {
class StandardLibrarySingletonObject
{
  public:
    StandardLibrarySingletonObject();
    ~StandardLibrarySingletonObject();
};
}
#endif
