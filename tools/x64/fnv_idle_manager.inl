#include <algorithm>
#include <cstring>
#include "AutoMemContext.h"
#include "fnv_bsa_hash.h"
#include "fnv_idle_manager.h"

namespace {
using namespace FnvStartup;
constexpr int AllGroups = ANIM_GROUP_WEAPON_ENUM_ANIM_GROUP_WEAPON_COUNT;
std::mutex animationLock;
std::unique_ptr<TESIdleManager> idleManager;

std::string Directory(const char* path)
{
    if (!path)
        return {};
    std::string name(path);
    std::replace(name.begin(), name.end(), '/', '\\');
    if (!ValidMeshPath(name))
        return {};
    const auto last = name.rfind('\\');
    return last == std::string::npos ? std::string() : name.substr(0, last);
}

void AddCopy(AnimationFiles& list, const std::string& file)
{
    auto bytes = std::make_unique<char[]>(file.size() + 1);
    std::memcpy(bytes.get(), file.c_str(), file.size() + 1);
    const char* name = bytes.get();
    list.AddHead(name);
    bytes.release();
}

AnimationListOwner NewList()
{
    return AnimationListOwner(new AnimationFiles, &FreeAnimationList);
}

// ModelLoader::BuildKFFileList (0x00447330). Search the parent directory of
// the model/IdleAnims key, not a directory literally named IdleAnims.
std::vector<std::string> Scan(const std::string& folder, bool locomotion, TESIdleManager* manager)
{
    AutoMemContext context(0x33);
    auto files = FindAnimationFiles(folder);
    if (locomotion)
    {
        const auto subfolder = folder + "\\Locomotion";
        auto more = FindAnimationFiles(subfolder);
        files.insert(files.end(), more.begin(), more.end());
        if (manager)
        {
            const auto hurt = subfolder + "\\Hurt";
            if (!manager->Find(hurt))
            {
                auto injured = FindAnimationFiles(hurt);
                if (!injured.empty())
                {
                    auto supplied = NewList();
                    for (auto& path : injured)
                        AddCopy(*supplied, path);
                    manager->AddRootIdleArray((hurt + "\\IdleAnims").c_str(), supplied.get(), true);
                }
            }
        }
    }
    return files;
}

void CopyGroup(AnimationFiles& destination, const IdleAnimationDirectoryEntry& entry, int group)
{
    for (const auto& name : entry.groups[group])
        AddCopy(destination, name);
}

AnimationListOwner BuildList(const char* path, bool locomotion, bool includeBase, int group)
{
    const auto folder = Directory(path);
    if (folder.empty() || group < 0 || group > AllGroups)
        return {nullptr, &FreeAnimationList};

    auto result = NewList();
    auto* root = idleManager ? idleManager->Find(folder) : nullptr;
    if (root && !root->groups[0].empty())
    {
        if (group == AllGroups)
        {
            for (int i = 0; i < AllGroups; ++i)
                CopyGroup(*result, *root, i);
        }
        else
        {
            if (includeBase && group)
                CopyGroup(*result, *root, 0);
            CopyGroup(*result, *root, group);
        }
    }
    else
    {
        // The initial (uncached) request returns the complete search. Only
        // subsequent requests select a group, as in the PC implementation.
        for (const auto& file : Scan(folder, locomotion, idleManager.get()))
            AddCopy(*result, file);
        if (idleManager && !root)
            idleManager->AddRootIdleArray(path, result.get(), false);
    }
    return result;
}
}

void FnvStartup::FreeAnimationList(AnimationFiles* files)
{
    for (auto* node = files; node; node = node->m_pkNext)
        delete[] node->m_item;
    delete files;
}

IdleAnimationDirectoryEntry::IdleAnimationDirectoryEntry(std::string name) : directory(std::move(name))
{
    roots.NiTLargePrimitiveArray<TESForm*>::SetSize(1);
    loose.NiTLargePrimitiveArray<TESForm*>::SetSize(1);
}

void IdleAnimationDirectoryEntry::ReleaseForms()
{
    for (auto* array : {&roots, &loose})
    {
        // Detaching a dying idle must not compact the array mid-iteration.
        while (array->GetSize())
            delete array->RemoveAt(array->GetSize() - 1);
        array->RemoveAll();
    }
}

IdleAnimationDirectoryEntry::~IdleAnimationDirectoryEntry() { ReleaseForms(); }

// 0x005ff950. FileFinder adds at the head, then AddRootFilenameList
// adds at the head again, restoring enumeration order within each group.
void IdleAnimationDirectoryEntry::SetFiles(const std::vector<std::string>& files)
{
    decltype(groups) replacement;
    for (const auto& filename : files)
    {
        ANIM_GROUP_MOVE_ENUM movement;
        ANIM_GROUP_WEAPON_ENUM group;
        bool armor;
        TESAnimGroup::ParseAnimationGroupFilename(filename.c_str(), movement, group, armor);
        if (group == ANIM_GROUP_WEAPON_ENUM_AGW_ONE_HAND_PISTOL)
        {
            const auto base = FnvStartup::BsaNormalize(filename.substr(filename.rfind('\\') + 1));
            if (base == "1hpleft.kf" || base == "1hpfastleft.kf" ||
                base == "1hmleft.kf" || base == "1hmfastleft.kf")
                group = ANIM_GROUP_WEAPON_ENUM_AGW_NONE;
        }
        replacement[group].push_back(filename);
    }
    groups.swap(replacement);
}

IdleAnimationDirectoryEntry* TESIdleManager::Find(const std::string& directory)
{
    auto found = directories.find(FnvStartup::BsaNormalize(directory));
    return found == directories.end() ? nullptr : found->second.get();
}

NiFormArray* TESIdleManager::GetRootIdleArray(const char* path)
{
    auto* entry = Find(Directory(path));
    return entry ? &entry->roots : nullptr;
}

NiFormArray* TESIdleManager::GetLooseIdleArray(const char* path)
{
    auto* entry = Find(Directory(path));
    return entry ? &entry->loose : nullptr;
}

// 0x00600170. A supplied list belongs to the caller. Reading it into
// owned strings also keeps forced Hurt roots independent of the parent.
IdleAnimationDirectoryEntry* TESIdleManager::AddRootIdleArray(const char* path, FnvStartup::AnimationFiles* supplied,
                                                              bool force)
{
    const auto directory = Directory(path);
    if (directory.empty() || (force && !supplied))
        return nullptr;
    if (auto* existing = Find(directory))
        return existing;

    auto entry = std::make_unique<IdleAnimationDirectoryEntry>(directory);
    if (supplied)
    {
        std::vector<std::string> files;
        for (auto* node = supplied; node; node = node->m_pkNext)
            if (node->m_item)
                files.emplace_back(node->m_item);
        std::reverse(files.begin(), files.end());
        entry->SetFiles(files);
    }
    else
        entry->SetFiles(Scan(directory, true, this));
    return directories.emplace(FnvStartup::BsaNormalize(directory), std::move(entry)).first->second.get();
}

void TESIdleManager::Rebuild()
{
    for (auto& pair : directories)
        pair.second->SetFiles(Scan(pair.second->directory, true, nullptr));
}

void TESIdleManager::ReleaseStorage_00600030()
{
    for (auto& pair : directories)
        pair.second->ReleaseForms();
}

void TESIdleManager::ClearOwnedForms()
{
    // Unpublish the roots before deleting forms: ClearData can query a
    // directory when it unlinks a form from its siblings.
    bInitialized = false;
    decltype(directories) old;
    old.swap(directories);
    old.clear();
    for (auto* form : loaded)
        delete form;
    loaded.clear();
}

TESIdleManager::~TESIdleManager() { ClearOwnedForms(); }

namespace FnvStartup {
void CreateIdleAnimationManager()
{
    const std::lock_guard<std::mutex> lock(animationLock);
    if (!idleManager)
        idleManager = std::make_unique<TESIdleManager>();
}

void DestroyIdleAnimationManager()
{
    std::unique_ptr<TESIdleManager> previous;
    const std::lock_guard<std::mutex> lock(animationLock);
    previous.swap(idleManager);
}

void RebuildAnimationLists()
{
    const std::lock_guard<std::mutex> lock(animationLock);
    if (idleManager)
        idleManager->Rebuild();
}

AnimationFiles* BuildKFFileList(const char* path, bool locomotion, bool includeBase, int group)
{
    const std::lock_guard<std::mutex> lock(animationLock);
    return BuildList(path, locomotion, includeBase, group).release();
}

// 0x0095ee80. Only the first-person folder has a plain root. The last
// locomotion variant is Toddler for the skeleton but Child for the model.
void PreloadPlayerAnimations(const char* firstPersonSkeleton, const char* playerModel)
{
    AutoMemContext context(0x34);
    const std::lock_guard<std::mutex> lock(animationLock);
    if (!idleManager)
        return;
    const auto preload = [](const char* model, bool first) {
        const auto directory = Directory(model);
        if (directory.empty())
            return;
        const auto add = [&](const std::string& folder) {
            idleManager->AddRootIdleArray((folder + "\\IdleAnims").c_str(), nullptr, false);
        };
        if (first)
            add(directory);
        const auto motion = directory + "\\Locomotion";
        add(motion);
        add(motion + "\\Hurt");
        add(motion + "\\Male");
        add(motion + "\\Female");
        add(motion + (first ? "\\Toddler" : "\\Child"));
    };
    preload(firstPersonSkeleton, true);
    preload(playerModel, false);
}

// 0x0095f210 and 0x0094e1d0 take extra *base* groups after the main list.
AnimationFiles* PlayerAnimationList(const char* path, bool toddler, bool female)
{
    const std::lock_guard<std::mutex> lock(animationLock);
    auto result = BuildList(path, true, false, AllGroups);
    if (idleManager && result)
    {
        const auto motion = Directory(path) + "\\Locomotion\\";
        const auto append = [&](const char* subfolder) {
            if (auto* entry = idleManager->Find(motion + subfolder))
                CopyGroup(*result, *entry, 0);
        };
        if (toddler)
            append("Toddler");
        append(female ? "Female" : "Male");
    }
    return result.release();
}
}
