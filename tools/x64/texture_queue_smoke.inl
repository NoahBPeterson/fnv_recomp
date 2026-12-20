// The scheduler, task vtable, archive lookup, cache, palette and texture
// factories are production code. No renderer is installed in this test.
#include "QueuedTexture.h"
#include "BGSTerrainChunkLoadTask.h"
#include "BGSDistantObjectBlock.h"
#include "BSArchiveLookup.h"
#include "BSFileEntry.h"
#include "BSFile.h"
#include "Archive.h"
#include "AutoMemContext.h"
#include "NiRenderer.h"
#include "NiAlphaProperty.h"
#include "NiGeometry.h"
#include "NiTriShapeData.h"
#include "IOManager.h"
#include "fnv_model_loader.h"
#include "fnv_world_loading.h"
#include "fnv_file_finder.h"
#include "BSTexturePaletteMap.inl"
#include "BSTexturePaletteLookup.inl"
#include <thread>
#include "fnv_bsa_hash.h"
#include "fnv_bsa_record.h"
#include <fstream>

extern IOManager* DAT_01202d98;
RecursiveSpinLock g_spinLock;
extern "C" __declspec(dllimport) unsigned long __stdcall GetCurrentThreadId();
extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);
// An unexpected failed read must fail the isolated test.
void FNV_Warning(const char*, ...) { std::abort(); }
#include "texture_queue_bodies.inl"

static_assert(offsetof(BGSTerrainChunkLoadTask, unk30) == sizeof(QueuedFileEntry));
static_assert(offsetof(BGSDistantObjectBlockLoadTask, bFadeQueuedCur) == sizeof(QueuedFileEntry));
static_assert(offsetof(BGSDistantObjectBlockLoadTask, bSkipLoad) == sizeof(QueuedFileEntry) + 0x21);
static_assert(offsetof(BGSDistantObjectBlockLoadTask, pWorldSpace) == sizeof(QueuedFileEntry) + 0x14);
static_assert(offsetof(BGSTerrainChunkLoadTask, world) == sizeof(QueuedFileEntry) + 0x14);
static_assert(offsetof(BGSTerrainChunkLoadTask, bCanceled) == sizeof(QueuedFileEntry) + 0x28);
static_assert(offsetof(BGSDistantObjectBlockLoadTask, bCanceled) == sizeof(QueuedFileEntry) + 0x20);

void ArchiveManager_Init(bool, const char*, const char*, unsigned);
void ClearArchiveTables();
void SetRetainStringAndOffsetTables(int, int, int);

static void CheckQueuedArchive(ModelLoader& loader)
{
    using namespace FnvStartup;
    // One v104 record. Store the virtual path in the payload and leave
    // the filename tables uncached, as in the PC request-by-entry path.
    constexpr char path[] = "textures\\queue.dds";
    constexpr unsigned pathSize = sizeof(path) - 1, folderSize = sizeof("textures"), fileSize = sizeof("queue.dds");
    constexpr unsigned header[] = {0x415342, 104, 36, 0x103, 1, 1, folderSize, fileSize, 2};
    const auto dir = BsaHashName("textures"), hash = BsaHashName("queue", ".dds");
    const BsaRecord folder{unsigned(dir), unsigned(dir >> 32), 1, 36 + 16 + fileSize};
    const BsaRecord record{unsigned(hash), unsigned(hash >> 32), pathSize + 1 + 4,
                           36 + 16 + 1 + folderSize + 16 + fileSize};
    {
        std::ofstream output("queue.bsa", std::ios::binary);
        output.write(reinterpret_cast<const char*>(header), sizeof(header));
        output.write(reinterpret_cast<const char*>(&folder), sizeof(folder));
        output.put(folderSize).write("textures", folderSize);
        output.write(reinterpret_cast<const char*>(&record), sizeof(record)).write("queue.dds", fileSize);
        output.put(pathSize).write(path, pathSize).write("DDS ", 4);
        assert(output.good());
    }
    ArchiveManager_Init(true, "", "", 0x200000);
    SetRetainStringAndOffsetTables(0, 0, 0);
    assert(MountArchiveFile("queue.bsa"));
    FileNameHash directory, file;
    FileNameHash::CreateDirectoryAndFileHashes(path, directory, file);
    auto* key = ArchiveManager::FindFileEntry(ARCHIVE_TYPE_INDEX_TEXTURES, directory, file, path);
    assert(key);
    PauseWorldLoading();
    assert(!loader.SetLoadTexturesDegraded(true));
    assert(loader.QueueTexture(path, 4, nullptr));
    auto held = loader.GetQueuedTextureFromMap(key);
    auto* task = static_cast<QueuedTexture*>(held.m_pObject);
    assert(task && task->GetLoadDegraded() && task->GetFileEntry() == key);
    assert(loader.SetLoadTexturesDegraded(false));
    const auto prior = NiTexture_GetLoadMethod();
    ResumeWorldLoading();
    LoadAllQueuedPriorities();
    assert(prior == NiTexture_GetLoadMethod() && !loader.GetQueuedTextureFromMap(key).m_pObject);
    auto* source = dynamic_cast<NiSourceTexture*>(task->spTexture.m_pObject);
    assert(source && source->m_pFile && !std::strcmp(source->m_pFile->FileName(), path));
    assert(!(task->flags & QueuedTexture::Cached) && source->m_pFile->GetFileSize() == 4);
    NiPointer<NiTexture> byEntry, byPath;
    FindTextureByEntry(key, byEntry);
    assert(FindTextureByPath(path, &byPath.m_pObject));
    assert(byEntry.m_pObject == source && byPath.m_pObject == source);
    assert(!loader.QueueTexture(path, 1, nullptr) && !DAT_01202d98->Outstanding());
    assert(BSTexturePalette_RemoveTexture(source));
    ClearArchiveTables();
    char bytes[4];
    assert(source->m_pFile->Read(bytes, 4) == 4 && !std::memcmp(bytes, "DDS ", 4));
    std::puts("Win32 queued archive: embedded path, deferred stream, palette keys and post-unmount payload passed.");
}

// Run both branches of the shared PC 006f7140 body without installing
// a renderer or instantiating unrelated, still unlinked mesh readers.
struct LODRequestFixture : QueuedFileEntry
{
    LODRequestFixture() : QueuedFileEntry(3) {}
    NiPointer<NiAVObject> spMesh, spNode;
};

static_assert(offsetof(BGSDistantObjectBlock, primaryTask) == 0x18);
static_assert(offsetof(BGSDistantObjectBlock, stingerTask) == 0x1c);
static_assert(offsetof(BGSDistantObjectBlock, completed) == 0x20);
static_assert(offsetof(BGSDistantObjectBlock, highPriority) == 0x23);
static_assert(offsetof(BGSDistantObjectBlock, highPriorityFailed) == 0x24);
static_assert(offsetof(BGSTerrainManager, bNeedsImmediateUpdate) == 0x28);

#include "terrain_queue_smoke.inl"
#include "terrain_visibility_smoke.inl"
#include "distant_scene_smoke.inl"
#include "terrain_segment_smoke.inl"
#include "mesh_dispatch_smoke.inl"

static void CheckDistantObjects()
{
    for (bool first : {false, true})
    {
        BGSDistantObjectBlock block{};
        NiPointer<LODRequestFixture> main, other;
        PublishDistantObjects(block, main, other, true);
        assert(!block.completed);
        main = new LODRequestFixture;
        other = new LODRequestFixture;
        NiPointer<NiAVObject> direct(new NiCamera), child(new NiCamera);
        {
            NiStream stream;
            stream.InsertObject(direct.m_pObject);
            RetainDistantObjects(stream, main->spMesh, main->spNode);
            assert(!main->spNode.m_pObject);
        }
        assert(main->spMesh.m_pObject == direct.m_pObject && direct->GetRefCount() == 2);
        {
            NiStream stream;
            auto* root = new NiNode(1);
            root->AttachChildInAvailableSlot(child.m_pObject, true);
            stream.InsertObject(root);
            RetainDistantObjects(stream, other->spMesh, other->spNode);
        }
        assert(other->spNode.m_pObject && other->spMesh.m_pObject == child.m_pObject);
        assert(child->GetRefCount() == 3);
        main->eState = first ? BS_TASK_STATE_FINISHED : BS_TASK_STATE_RUNNING;
        other->eState = first ? BS_TASK_STATE_RUNNING : BS_TASK_STATE_COMPLETED;
        PublishDistantObjects(block, main, other, true);
        assert(!block.completed && bool(main.m_pObject) != first && bool(other.m_pObject) == first);
        (first ? other : main)->eState = BS_TASK_STATE_FINISHED;
        PublishDistantObjects(block, main, other, true);
        assert(block.completed && !main.m_pObject && !other.m_pObject);
        assert(block.mesh.m_pObject == direct.m_pObject && !block.node.m_pObject);
        assert(block.stinger.m_pObject && child->GetRefCount() == 2);
        block.completed = false;
        main = new LODRequestFixture;
        main->eState = BS_TASK_STATE_CANCELED;
        PublishDistantObjects(block, main, other, false);
        assert(block.completed && !main.m_pObject && block.mesh.m_pObject == direct.m_pObject);
        block.stinger = nullptr;
        block.mesh = nullptr;
        assert(child->GetRefCount() == 1 && direct->GetRefCount() == 1);
    }
    std::puts("Win32 LOD roots: direct and child lifetimes, both orders and cancellation passed.");
}

static void CheckLODChildren(ModelLoader& loader)
{
    using namespace FnvStartup;
    NiPointer<QueuedFile> parent(new QueuedFile(2));
    parent->eState = BS_TASK_STATE_COMPLETED;
    NiPointer<QueuedFile> job(new QueuedFileEntry(3));
    auto& file = *static_cast<QueuedFileEntry*>(job.m_pObject);
    assert(LODFileIndex(file) == 1);
    file.SetParent(parent.m_pObject);

    PauseWorldLoading();
    file.ownedEntry = file.pFileEntry = new BSFileEntry{};
    file.archiveIndex = 11;
    assert(LODFileIndex(file) == 11);
    // The archive snapshot isn't the readiness byte.
    FinishLODChildren(file, false);
    assert(file.eState == BS_TASK_STATE_PENDING && !DAT_01202d98->Outstanding());
    file.SetFileEntry(nullptr);

    NiPointer<NiSourceTexture> cached(new NiSourceTexture);
    BSFileEntry key{};
    cached->SetTexturePath(NiFixedString("textures\\lod.dds"));
    TextureFileEntrySetter::SetTexture(cached.m_pObject, &key);
    assert(loader.QueueTexture(&key, 2, &file));
    assert(file.GetChildCountFinished() == 1 && file.GetAllChildrenFinished());
    FinishLODChildren(file, false);
    assert(!DAT_01202d98->Outstanding());
    NiPointer<QueuedFile> sibling(new QueuedFile(1));
    sibling->SetParent(&file);
    FinishLODChildren(file, true);
    assert(!DAT_01202d98->Outstanding() && file.eState == BS_TASK_STATE_PENDING);
    sibling->eState = BS_TASK_STATE_COMPLETED;
    sibling->OnChildCompletion();
    assert(file.GetChildCountFinished() == 2 && file.GetAllChildrenFinished());
    FinishLODChildren(file, true);
    assert(DAT_01202d98->Outstanding() == 1 && file.eState == BS_TASK_STATE_QUEUED);
    FinishLODChildren(file, true);
    assert(DAT_01202d98->Outstanding() == 1 && !parent->GetChildCountFinished());
    ResumeWorldLoading();
    LoadAllQueuedPriorities();
    assert(parent->GetChildCountFinished() == 1);
    FinishLODChildren(file, true);
    assert(!DAT_01202d98->Outstanding() && parent->GetChildCountFinished() == 1);
    assert(BSTexturePalette_RemoveTexture(cached.m_pObject));

    NiPointer<QueuedFile> other(new QueuedFile(2));
    other->SetParent(parent.m_pObject);
    other->eState = BS_TASK_STATE_COMPLETED;
    FinishLODChildren(*other, true);
    assert(parent->GetChildCountFinished() == 2 && !DAT_01202d98->Outstanding());
    std::puts("Win32 LOD: pending/queued/completed, cached and delayed children, parent and archive index passed.");
}

static void CheckTextureQueue()
{
    using namespace FnvStartup;
    const auto live = NiRefObject::ms_lObjectCount;
    assert(!DAT_011a9594 && !g_modelLoader && !DAT_01202d98);
    assert(InitializeFileFinder(".", 0, false));
    StartWorldLoadingServices(false);
    {
        auto& loader = *g_modelLoader;
        assert(!loader.IsLoadTexturesDegraded() && NiTexture_GetLoadMethod() == 3);
        assert(!loader.SetLoadTexturesDegraded(true));
        NiTexture_SetLoadMethod(7);
        std::thread other([&] {
            assert(!loader.IsLoadTexturesDegraded() && NiTexture_GetLoadMethod() == 3);
            NiTexture_SetLoadMethod(1);
            assert(!loader.SetLoadTexturesDegraded(true));
            assert(loader.SetLoadTexturesDegraded(false) && NiTexture_GetLoadMethod() == 1);
        });
        other.join();
        assert(loader.IsLoadTexturesDegraded() && NiTexture_GetLoadMethod() == 7);
        BSFileEntryMap entries;
        TextureCacheMap maps[TextureCacheMap::PriorityCount];
        DAT_011f4468 = &entries;
        BSTexturePalette_pTexMapA = maps;
        BSFileEntry key{}, sameContent{};
        NiPointer<NiSourceTexture> texture(new NiSourceTexture);
        texture->SetTexturePath(NiFixedString("textures\\queued.dds"));
        NiPointer<QueuedFile> first(new QueuedFile(1)), second(new QueuedFile(2));
        first->eState = second->eState = BS_TASK_STATE_COMPLETED;
        PauseWorldLoading();
        assert(loader.QueueTexture(&key, 5, first.m_pObject));
        auto held = loader.GetQueuedTextureFromMap(&key);
        auto* task = static_cast<QueuedTexture*>(held.m_pObject);
        assert(task && task->GetLoadDegraded() && task->GetInQueuedTextureMap());
        task->SetFileName_00c3cee0("textures\\queued.dds");
        assert(task->GetFileEntry() == &key);
        assert(!loader.GetQueuedTextureFromMap(&sameContent).m_pObject);
        assert(!loader.InsertQueuedTexture(&key, task));
        assert(loader.SetLoadTexturesDegraded(false));
        assert(loader.QueueTexture(&key, 2, second.m_pObject));
        assert(loader.GetQueuedTextureFromMap(&key).m_pObject == task);
        assert(task->GetPriority() == 2 && !task->GetLoadDegraded() && task->GetInQueuedTextureMap());
        assert(task->eState == BS_TASK_STATE_QUEUED && DAT_01202d98->Outstanding() == 1);
        assert(loader.ReuseQueuedTexture(&key, 4, second.m_pObject));
        assert(task->GetPriority() == 2 && second->GetChildCount() == 1);
        TextureFileEntrySetter::SetTexture(texture.m_pObject, &key);
        ResumeWorldLoading();
        LoadAllQueuedPriorities();
        assert(!loader.GetQueuedTextureFromMap(&key).m_pObject && !task->GetInQueuedTextureMap());
        assert(task->spTexture.m_pObject == texture.m_pObject && (task->flags & QueuedTexture::Cached));
        assert(first->GetChildCountFinished() == 1 && second->GetChildCountFinished() == 1);
        assert(!loader.QueueTexture(&key, 1, nullptr));
        assert(loader.QueueTexture(&key, 1, first.m_pObject));
        assert(first->GetChildCountFinished() == 2 && !DAT_01202d98->Outstanding());
        assert(BSTexturePalette_RemoveTexture(texture.m_pObject));
        PauseWorldLoading();
        assert(loader.QueueTexture(&sameContent, 3, nullptr));
        auto canceled = loader.GetQueuedTextureFromMap(&sameContent);
        assert(canceled.m_pObject && DAT_01202d98->TryCancel(canceled.m_pObject));
        assert(canceled->eState == BS_TASK_STATE_CANCELED);
        assert(!loader.GetQueuedTextureFromMap(&sameContent).m_pObject);
        assert(!static_cast<QueuedTexture*>(canceled.m_pObject)->GetInQueuedTextureMap());
        ResumeWorldLoading();
        assert(!DAT_01202d98->Outstanding());
        CheckDistantObjects();
        CheckDistantScene();
        CheckTerrainSegments();
        MeshDispatch::Check();
        CheckTerrainObjects();
        CheckTerrainVisibility();
        CheckLODChildren(loader);
        CheckQueuedArchive(loader);
        NiTexture_SetLoadMethod(3);
        BSTexturePalette_pTexMapA = nullptr;
        DAT_011f4468 = nullptr;
    }
    StopWorldLoadingServices();
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 texture queue: per-thread settings, shared request, parent notifications, cache and cancellation passed.");
}
