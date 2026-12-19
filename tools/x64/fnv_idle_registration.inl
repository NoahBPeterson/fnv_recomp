// IDLE forms are registered on the game loading thread. Do not hold
// animationLock across a virtual InitItem call, which can load more data.
namespace FnvStartup {
void AddLoadedIdle(TESIdleForm* form)
{
    if (!idleManager || !form)
        return;
    auto& list = idleManager->loaded;
    if (std::find(list.begin(), list.end(), form) == list.end())
        list.push_back(form);
}

void InitializeLoadedIdles()
{
    if (idleManager)
        idleManager->InitializeIdleAnimations();
}

bool IdlesInitialized() { return idleManager && idleManager->bInitialized; }

void ClearLoadedIdles(bool releaseDirectories)
{
    if (!idleManager)
        return;
    if (releaseDirectories)
        idleManager->ClearOwnedForms();
    else
        idleManager->ReleaseStorage_00600030();
}

NiFormArray* GetIdleForms(TESIdleForm* form, bool loose, bool create)
{
    if (!form || !idleManager)
        return nullptr;
    char path[260];
    TESIdleManager::GetIdleDirName(form->GetModelFilePath(), path);
    const std::lock_guard<std::mutex> lock(animationLock);
    auto* entry = create ? idleManager->AddRootIdleArray(path, nullptr, false)
                         : idleManager->Find(Directory(path));
    return entry ? (loose ? &entry->loose : &entry->roots) : nullptr;
}
}
