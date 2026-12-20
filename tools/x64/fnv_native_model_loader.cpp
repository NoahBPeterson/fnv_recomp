// ModelLoader owns the cache. The queue and an animation using a model
// each hold their own independent reference.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "fnv_model_loader.h"
#include "QueuedTexture.h"
#include "fnv_animation_paths.h"
#include "fnv_bsa_hash.h"
#include "NiControllerSequence.h"
#include "TESAnimGroup.h"
#include "IOManager.h"
#include <cstring>
#include <intrin.h>
#include <memory>
#include <mutex>
#include <unordered_map>

extern IOManager* DAT_01202d98;

namespace FnvStartup {
std::string ModelKey(const char* name)
{
    auto key = BsaNormalize(name ? name : "");
    if (key.compare(0, 12, "data\\meshes\\") == 0)
        key.erase(0, 12);
    else if (key.compare(0, 7, "meshes\\") == 0)
        key.erase(0, 7);
    return ValidMeshPath(key) ? key : std::string();
}
}

KFModel::KFModel(const char* name, NiControllerSequence* root, TESAnimGroup* anim)
    : filename(new char[std::strlen(name) + 1]), sequence(root), group(anim), references(0)
{
    std::memcpy(filename, name, std::strlen(name) + 1);
    sequence->IncRefCount();
    group->IncRefCount();
}
KFModel::~KFModel()
{
    group->DecRefCount();
    sequence->DecRefCount();
    delete[] filename;
}
KFModel::operator const char*() const { return filename; }
void KFModel::AcquireReference() { IncRefCount(); }
void KFModel::IncRefCount() { _InterlockedIncrement(&references); }
void KFModel::DecRefCount()
{
    if (!_InterlockedDecrement(&references))
        delete this;
}

struct ModelLoader::Cache {
    struct Release { void operator()(KFModel* p) const { p->DecRefCount(); } };
    std::mutex lock;
    std::unordered_map<std::string, std::unique_ptr<KFModel, Release>> models;
    std::unordered_map<BSFileEntry*, NiPointer<QueuedFile>> textures;
};

ModelLoader::ModelLoader() : cache(new Cache) {}
ModelLoader::~ModelLoader() { delete cache; }

// @fnv 0x00448ed0: identity keys, with replace disabled.
bool ModelLoader::InsertQueuedTexture(BSFileEntry* entry, QueuedTexture* task)
{
    std::lock_guard<std::mutex> guard(cache->lock);
    return cache->textures.try_emplace(entry, static_cast<QueuedFile*>(task)).second;
}

// @fnv 0x00448f80: take the caller's reference before releasing the lock.
NiPointer<QueuedFile> ModelLoader::GetQueuedTextureFromMap(BSFileEntry* entry)
{
    std::lock_guard<std::mutex> guard(cache->lock);
    const auto found = cache->textures.find(entry);
    return found == cache->textures.end() ? NiPointer<QueuedFile>(nullptr) : found->second;
}

// @fnv 0x00448f50
void ModelLoader::RemoveQueuedTextureFromMap(BSFileEntry* entry)
{
    // Destruction can re-enter the loader. Drop the cache's reference outside its lock.
    decltype(cache->textures)::node_type removed;
    {
        std::lock_guard<std::mutex> guard(cache->lock);
        removed = cache->textures.extract(entry);
    }
}
void ModelLoader::CancelAllFiles_00448420()
{
    if (DAT_01202d98)
        DAT_01202d98->CancelAllTasks();
}

KFModel* ModelLoader::FindKFModel(const char* filename)
{
    auto key = FnvStartup::ModelKey(filename);
    std::lock_guard<std::mutex> guard(cache->lock);
    const auto found = cache->models.find(key);
    return found == cache->models.end() ? nullptr : found->second.get();
}
KFModel* ModelLoader::PublishKF(KFModel* model)
{
    if (!model)
        return nullptr;
    auto key = FnvStartup::ModelKey(*model);
    if (key.empty())
        return nullptr;
    std::lock_guard<std::mutex> guard(cache->lock);
    auto& slot = cache->models[key];
    if (!slot)
    {
        model->IncRefCount();
        slot.reset(model);
    }
    return slot.get();
}
