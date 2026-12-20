#pragma once
#include "IO_TASK_PRIORITY.h"

class BSFileEntry;
class NiNode;
class NiControllerSequence;
class TESAnimGroup;
class TESModel;
class TESObjectREFR;
class Task43E;
class QueuedFile;
class QueuedTexture;
class Model;
struct Root490;
namespace fnv_0043baf0 { struct FUN_0043baf0; }
template<class T> class NiPointer;
template<class T> class BSSimpleList;

class KFModel;

class ModelLoader
{
public:
    ModelLoader();
    ~ModelLoader();
    ModelLoader(const ModelLoader&) = delete;
    ModelLoader& operator=(const ModelLoader&) = delete;
    KFModel* LoadKF(const char*);
    KFModel* FindKFModel(const char*);
    KFModel* PublishKF(KFModel*);
    void NewItem(void*);
    void ModelLoader_ClearUnusedModels(bool);
    void CancelAllFiles_00448420();
    BSSimpleList<const char*>* GetModelFileList(const char*, bool, bool, int);
    bool IsLoadTexturesDegraded();
    bool SetLoadTexturesDegraded(bool degraded);
    bool QueueTexture(const char* filename, int priority, QueuedFile* parent);
    bool QueueTexture(BSFileEntry* entry, int priority, QueuedFile* parent);
    bool ReuseQueuedTexture(BSFileEntry* entry, int priority, QueuedFile* parent);
    bool InsertQueuedTexture(BSFileEntry* entry, QueuedTexture* task);
    NiPointer<QueuedFile> GetQueuedTextureFromMap(BSFileEntry* entry);
    void RemoveQueuedTextureFromMap(BSFileEntry* entry);
    bool EnqueueFile(const char*, IO_TASK_PRIORITY, QueuedFile*);
    bool DispatchVirtualCall(char*, fnv_0043baf0::FUN_0043baf0*);
    bool GetModel(char*, NiPointer<Model>&);
    void LoadModel(const char*, NiPointer<Model>&);
    void ProcessModelRequest(TESModel*, int, Task43E*, int, bool, int, int);
    void QueueFileList(BSSimpleList<const char*>*, IO_TASK_PRIORITY, QueuedFile*, const char*);
    void ProcessQueuedFile();
    static void UpdateLoadingStatusCallback();
    void UpdateLoadingStatus();
    void DispatchAnimIdle(QueuedFile*);
    void UpdateReferenceNode(TESObjectREFR*, NiNode*);
    void UpdateModelNode(NiNode*);
    void LockFreeStringMap_Model_LockFreeStringMapIterator_dtor();
    void LockFreeStringMap_KFModel_LockFreeStringMapIterator_dtor();
    void Object_SetVirtualTable_00449940();
    void Object_SetVirtualTable_004499a0();
    // Character and FaceGen callers also use these distinct, typed requests.
    void ProcessModelRequest(TESModel*, int, QueuedFile*, int, bool, bool, bool);
    void QueueEGMFile(TESModel*, int, QueuedFile*, unsigned int);
    void QueueTRIFile(TESModel*, int, QueuedFile*, unsigned int);
    void CallContainedObject();
    void ModelLoader_UnlockModelMap();
    void ProcessModelRequest(TESModel*, IO_TASK_PRIORITY, QueuedFile*, int, bool, bool, bool);
    void QueueFile(const char*, IO_TASK_PRIORITY, QueuedFile*, int, bool, bool, bool);
    void ModelLoader_ReleaseFile(const char*);
    NiNode* LoadFile(const char*, int, bool, bool, bool, bool);
private:
    struct Cache;
    Cache* cache;
};
extern ModelLoader* g_modelLoader;
