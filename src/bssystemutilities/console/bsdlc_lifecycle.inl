// Owned by the DLC singleton in bsawardssystemutility_console.cpp, separate from the Steam imports.
#include "fnv_native_content.h"
#include "fnv_native_system_utility.h"
#include "MemoryManagerGlobals.h"
#include "BSSystemUtility.h"

namespace {
DownloadableContentManager* contentOwner;

template<class P>
void ResetList(BSSimpleList<P>& head)
{
    auto* node = head.m_pkNext;
    while (node) {
        auto* next = node->m_pkNext;
        // These nodes contain only an item and their next pointer. Neither
        // is owned by the node itself. The caller handles owned items.
        g_memoryManager.Deallocate(node);
        node = next;
    }
    head.m_pkNext = nullptr;
    head.m_item = nullptr;
}
}

// @fnv 0x00af2760
void BSDLCSystemUtility_Destroy() { FnvStartup::DestroyDownloadableContentUtility(); }

template<> BSSimpleList<ContentMountRecord*>::BSSimpleList() : m_item(nullptr), m_pkNext(nullptr) {}
template<> BSSimpleList<ContentMountRecord*>::~BSSimpleList() { ResetList(*this); }
template<> BSSimpleList<char*>::BSSimpleList() : m_item(nullptr), m_pkNext(nullptr) {}
template<> BSSimpleList<char*>::~BSSimpleList() { ResetList(*this); }
template<> bool BSSimpleList<unsigned char*>::IsEmpty() { return !m_pkNext && !m_item; }
template<> BSSimpleList<unsigned char*>::BSSimpleList() : m_item(nullptr), m_pkNext(nullptr) {}
template<> BSSimpleList<unsigned char*>::~BSSimpleList() { ResetList(*this); }
template<> void BSSimpleList<unsigned char*>::RemoveAll() { ResetList(*this); }

// @fnv 0x00af27c0
DownloadableContentManager::DownloadableContentManager()
    : m_uiContentCount(0), m_pFirstService(nullptr), m_pSecondService(nullptr)
{}

// @fnv 0x00af2850
DownloadableContentManager::~DownloadableContentManager()
{
    UnloadDLC(false);
}

bool DownloadableContentManager::IsContentAvailable() { return m_kContentEntries.m_item != nullptr; }

// @fnv 0x00af2c20
// The PC platform hook returns immediately. Mount still needs the list.
void DownloadableContentManager::UnmountDLC()
{
}

// @fnv 0x00af2a60
void DownloadableContentManager::UnloadDLC(bool unmount)
{
    if (unmount)
        UnmountDLC();
    // PC 0x00af2a60 frees package descriptors. The descriptor destructor
    // at 0x00b008a0 has no additional behavior; list nodes own no payloads.
    for (auto* node = &m_kContentEntries; node; node = node->m_pkNext)
        if (node->m_item)
            g_memoryManager.Deallocate(node->m_item);
    ResetList(m_kContentEntries);
}

// @fnv 0x00af26c0
DownloadableContentManager& DownloadableContentManager::BSDLCSystemUtility_QInstance()
{
    if (!contentOwner)
        contentOwner = new DownloadableContentManager;
    return *contentOwner;
}

namespace FnvStartup {
void EnsureDownloadableContentUtility() { DownloadableContentManager::BSDLCSystemUtility_QInstance(); }
void TickDownloadableContentUtility() { EnsureDownloadableContentUtility(); } // PC 0x00af2c80 returns.
void DestroyDownloadableContentUtility()
{
    delete contentOwner;
    contentOwner = nullptr;
}
}

// @fnv 0x005dfa10
// pdb: BSSystemUtility::QDLCUtility | TESDataHandler.obj | debug, upstream name already matches, high
DownloadableContentManager& BSSystemUtility::QDLCUtility()
{
    return DownloadableContentManager::BSDLCSystemUtility_QInstance();
}

// @fnv 0x00af2b10
// src: XBOX_RETAIL_PDB 0x00af2b10
// pdb: BSDLCSystemUtility::MountDLC | BSDLCSystemUtility_Xenon.obj | retail, call graph (shared callers), high
// pdb params: anPlayerIndex, cb
// pdb locals: count, plist, rv, package
unsigned int DownloadableContentManager::BSDLCSystemUtility_MountDLC(unsigned int anPlayerIndex, MountCallback cb)
{
    UnmountDLC();
    unsigned int count = 0;
    for (auto* node = &m_kContentEntries; node; node = node->m_pkNext)
        if (node->m_item)
            ++count;
    if (!cb)
        return count;

    unsigned int index = 0;
    for (auto* node = &m_kContentEntries; node && (node->m_pkNext || node->m_item); node = node->m_pkNext)
        cb(index++, count - 1, true, node->m_item);
    cb(~0u, ~0u, false, nullptr);
    return 0;
}
