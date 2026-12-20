#pragma once
#include "ModelLoader.h"

class KFModel
{
public:
    KFModel(const char*, NiControllerSequence*, TESAnimGroup*);
    ~KFModel();
    TESAnimGroup* GetAnimGroup() const { return group; }
    NiControllerSequence* GetControllerSequence() const { return sequence; }
    operator const char*() const;
    void AcquireReference();
    void IncRefCount();
    void DecRefCount();
    KFModel(const KFModel&) = delete;
    KFModel& operator=(const KFModel&) = delete;
private:
    char* filename;
    NiControllerSequence* sequence;
    TESAnimGroup* group;
    volatile long references;
};
