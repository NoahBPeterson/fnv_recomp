// ONAM ownership: IDs are disk-sized, owners are live TESFile pointers.
#include <memory>
#include <mutex>
#include <unordered_map>

namespace {
using TempOwnerMap = std::unordered_map<unsigned, TESFile*>;
std::unique_ptr<TempOwnerMap> tempOwners;
std::mutex tempOwnersLock;
}

void TESFile::SetTempIDOwnerForForm(unsigned id, TESFile* file) // 0x00473f20
{
    if (!file)
        return;
    const std::lock_guard<std::mutex> guard(tempOwnersLock);
    if (!tempOwners)
        tempOwners = std::make_unique<TempOwnerMap>();
    (*tempOwners)[id] = file;
    file->SetTempIDOwner(true);
}

TESFile* TESFile::GetTempIDOwnerFile(unsigned id) // 0x00474060
{
    const std::lock_guard<std::mutex> guard(tempOwnersLock);
    if (!tempOwners)
        return nullptr;
    auto found = tempOwners->find(id);
    return found == tempOwners->end() ? nullptr : found->second;
}

bool TESFile::GetTempIDCanLoadFromFile(unsigned id, TESFile* file) // 0x00473ff0
{
    auto* owner = id ? GetTempIDOwnerFile(id) : nullptr;
    if (!owner)
        return true;
    if (!file)
        return false;
    auto* root = file->GetThreadSafeRootFile();
    return owner == (root ? root : file);
}

void TESFile::ClearTempIDOwner() // 0x00473d90
{
    const std::lock_guard<std::mutex> guard(tempOwnersLock);
    if (!GetTempIDOwner())
        return;
    SetTempIDOwner(false);
    if (!tempOwners)
        return;
    for (auto entry = tempOwners->begin(); entry != tempOwners->end();)
    {
        if (entry->second == this)
            entry = tempOwners->erase(entry);
        else
            ++entry;
    }
    if (tempOwners->empty())
        tempOwners.reset();
}
