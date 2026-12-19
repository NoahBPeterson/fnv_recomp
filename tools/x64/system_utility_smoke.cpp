#include "BSSystemUtility.h"
#include "fnv_native_allocator.h"
#include "fnv_native_system_utility.h"

#include <cstdio>
#include <cstring>
#ifdef FNV_UTILITY_MODULE_TEST
#include "fnv_native_content.h"
#include "fnv_setting_globals.h"
#include "INISettingCollection.h"
#include "SettingT.h"
#include <new>

extern unsigned int gCachedLanguage;
#endif

namespace {
int eventValue;
int modeCalls;
unsigned char lastMode;

void ReceiveEvent(int event) { eventValue = event; }
void ReceiveMode(unsigned char mode) { lastMode = mode; ++modeCalls; }

#define CHECK(expr) if (!(expr)) { std::fprintf(stderr, "System utility: %s failed at line %d\n", #expr, __LINE__); return 1; }
}

#ifdef FNV_UTILITY_MODULE_TEST
namespace {
int CheckSettingsAndSave()
{
    using Info = BSSysInfoSystemUtility;
    CHECK(gCachedLanguage == ~0u);
    CHECK(Info::GetRandomGenerator() == 0);
    auto* collection = SettingT<INISettingCollection>::GetCollection();
    const struct { const char* language; unsigned index; } cases[] = {
        {"unknown", ~0u}, {"fReNcH", 2}, {"Italian", 4}, {"GERMAN", 1},
        {"Spanish", 3}, {"english-US", 0}
    };
    for (const auto& item : cases) {
        auto* file = std::fopen("utility.ini", "w");
        CHECK(file);
        std::fprintf(file, "[General]\nsLanguage=%s\n", item.language);
        CHECK(std::fclose(file) == 0);
        collection->j_ReadSettingsFromFile_SettingCollection_VSetting_QEAA_NPEBD_Z("utility.ini");
        CHECK(std::strcmp(g_011c3cb4.String(), item.language) == 0);
        if (item.index == ~0u)
            CHECK(Info::GetRandomGenerator() == 0); // still cached
        gCachedLanguage = ~0u;
        CHECK(Info::GetRandomGenerator() == item.index);
    }

    auto* saves = BSSaveDataSystemUtility_GetSingleton();
    auto& name = saves->MostRecentEntry.m_kName;
    BSSaveDataSystemUtility__SaveDataEntry entry{"unchanged"};
    name[0] = 0;
    CHECK(!saves->GetMostRecentlyAccessedSaveDataEntry(entry));
    std::memset(name, 'x', sizeof name);
    CHECK(!saves->GetMostRecentlyAccessedSaveDataEntry(entry));
    CHECK(std::strcmp(entry.m_kName, "unchanged") == 0);
    name[sizeof(name) - 1] = 0;
    CHECK(saves->GetMostRecentlyAccessedSaveDataEntry(entry));
    CHECK(std::memcmp(entry.m_kName, name, sizeof name) == 0);
    CHECK(saves->GetMostRecentlyAccessedSaveDataEntry(saves->MostRecentEntry));
    name[0] = 0;
    return 0;
}

const ContentMountRecord* expected[2];
unsigned callbacks;
bool valid = true;
void ReceivePackage(unsigned index, unsigned last, bool mounted, const ContentMountRecord* record)
{
    if (callbacks < 2)
        valid &= mounted && index == callbacks && last == 1 && record == expected[callbacks];
    else
        valid &= !mounted && index == ~0u && last == ~0u && !record;
    ++callbacks;
}

int CheckMount()
{
    using Node = BSSimpleList<ContentMountRecord*>;
    DownloadableContentManager manager;
    auto& head = manager.m_kContentEntries;
    CHECK(!manager.IsContentAvailable());
    auto* storage = FnvMemory::Allocate(sizeof(Node));
    CHECK(storage);
    head.m_pkNext = new (storage) Node;
    auto* first = FnvMemory::Allocate(sizeof(ContentMountRecord));
    auto* second = FnvMemory::Allocate(sizeof(ContentMountRecord));
    CHECK(first && second);
    expected[0] = head.m_item = new (first) ContentMountRecord(11);
    expected[1] = head.m_pkNext->m_item = new (second) ContentMountRecord(22);
    CHECK(manager.BSDLCSystemUtility_MountDLC(0, nullptr) == 2);
    CHECK(manager.BSDLCSystemUtility_MountDLC(0, ReceivePackage) == 0);
    CHECK(callbacks == 3 && valid && manager.IsContentAvailable());
    manager.UnloadDLC(true);
    CHECK(!manager.IsContentAvailable() && !head.m_pkNext);
    CHECK(!FnvMemory::Size(expected[0]) && !FnvMemory::Size(expected[1]) && !FnvMemory::Size(storage));
    CHECK(!manager.BSDLCSystemUtility_MountDLC(0, nullptr));
    return 0;
}

// Core also uses this specialization. The list owns the linked nodes,
// not the character data; only the separate package list owns descriptors.
int CheckStringListOwnership()
{
    using Node = BSSimpleList<char*>;
    char* borrowed = static_cast<char*>(FnvMemory::Allocate(8));
    void* storage = FnvMemory::Allocate(sizeof(Node));
    CHECK(borrowed && storage);
    std::memcpy(borrowed, "package", 8);
    {
        Node head;
        head.m_item = borrowed;
        head.m_pkNext = new (storage) Node;
        head.m_pkNext->m_item = borrowed;
    }
    CHECK(!FnvMemory::Size(storage));
    CHECK(FnvMemory::Size(borrowed) && std::strcmp(borrowed, "package") == 0);
    FnvMemory::Free(borrowed);
    return 0;
}
}
#endif

int main()
{
    CHECK(FnvMemory::Initialize());
#ifdef FNV_UTILITY_MODULE_TEST
    CHECK(CheckSettingsAndSave() == 0);
    CHECK(CheckMount() == 0);
    CHECK(CheckStringListOwnership() == 0);
    std::puts("BSMain languages, save names, DLC mount/unload and list ownership passed.");
#endif
    auto& utility = BSSystemUtility::QInstance();
    CHECK(&utility == &BSSystemUtility::QInstance());
    for (unsigned pass = 1; pass <= 2; ++pass) {
        utility.Initialize("Fallout: New Vegas", "Fallout", pass);
#ifdef FNV_UTILITY_MODULE_TEST
        auto& dlc = utility.QDLCUtility();
        CHECK(&dlc == &DownloadableContentManager::BSDLCSystemUtility_QInstance());
        CHECK(!dlc.IsContentAvailable());
        auto* live = FnvMemory::Allocate(sizeof(ContentMountRecord));
        CHECK(live);
        dlc.m_kContentEntries.m_item = new (live) ContentMountRecord(pass);
#endif
        auto& disc = FnvStartup::DiscBoot();
        CHECK(std::strcmp(disc.cTitleID, "Fallout") == 0 && disc.uiParentalLevel == pass);
        CHECK(FnvStartup::SystemInfo().eLanguage == BSSysInfoSystemUtility::LANGUAGE_UNKNOWN);
        CHECK(!BSSaveDataSystemUtility_GetSingleton()->pSaveDataFile);
        auto& strings = FnvStartup::SystemStrings();
        strings.SetStringAt(3, "native Windows");
        strings.SetStringAt(3, strings.pcStrings[3]);
        CHECK(strings.pcStrings[3] && std::strcmp(strings.pcStrings[3], "native Windows") == 0);
        strings.SetStringAt(3, strings.pcStrings[3] + 7);
        const auto* old = strings.pcStrings[3];
        CHECK(old && std::strcmp(old, "Windows") == 0 && FnvMemory::Size(old));
        strings.SetStringAt(7, "temporary");
        strings.SetStringAt(7, nullptr);
        CHECK(!strings.pcStrings[7]);
        utility.SetEventCallback(&ReceiveEvent);
        utility.SetModeCallback(&ReceiveMode);
        utility.NotifyEvent(0x1001);
        utility.SetValue(2);
        utility.SetValue(2);
        CHECK(eventValue == 0x1001 && lastMode == 2 && modeCalls == static_cast<int>(pass));
        utility.Update_00af3340();
        utility.Destroy();
#ifdef FNV_UTILITY_MODULE_TEST
        CHECK(!FnvMemory::Size(live));
#endif
        CHECK(strings.pcStrings[3] == nullptr && FnvMemory::Size(old) == 0);
        utility.NotifyEvent(0x1002);
        utility.SetValue(9);
        CHECK(eventValue == 0x1001 && modeCalls == static_cast<int>(pass));
    }
    std::printf("%u-bit platform utility: initialization, callbacks, string replacement, cleanup and restart passed.\n",
                static_cast<unsigned>(sizeof(void*) * 8));
}
