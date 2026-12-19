#pragma once

#include "BSSimpleList.h"

// PC 0x00af29db allocates eight bytes. 0x00b008b0 stores the table's
// second word; the second record field has no confirmed use on this path.
class ContentMountRecord {
public:
    explicit ContentMountRecord(unsigned value) : package(value) {}
    unsigned package;
    unsigned reserved{};
};
static_assert(sizeof(ContentMountRecord) == 8, "PC DLC record size");
class DownloadableContentEntry;
class DownloadableContentInfo;

class DownloadableContentManager {
public:
    using MountCallback = void (*)(unsigned, unsigned, bool, const ContentMountRecord*);

    DownloadableContentManager();
    ~DownloadableContentManager();
    static DownloadableContentManager& BSDLCSystemUtility_QInstance();
    bool IsContentAvailable();
    void UnmountDLC();
    void UnloadDLC(bool unmount);
    unsigned BSDLCSystemUtility_MountDLC(unsigned playerIndex, MountCallback callback);

    unsigned m_uiContentCount;
    DownloadableContentEntry* m_pFirstService;
    DownloadableContentInfo* m_pSecondService;
    BSSimpleList<ContentMountRecord*> m_kContentEntries;
    BSSimpleList<ContentMountRecord*> m_kMountedPackages;
    BSSimpleList<char*> m_kMountedPackageNames;
};

bool EnqueueNativeAward(int id);
