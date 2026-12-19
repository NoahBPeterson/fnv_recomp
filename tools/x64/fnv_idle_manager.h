#pragma once

#include <array>
#include <map>
#include <memory>
#include <mutex>
#include "ANIM_GROUP_MOVE_ENUM.h"
#include "ANIM_GROUP_WEAPON_ENUM.h"
#include "BSSimpleList.h"
#include "NiFormArray.h"
#include "fnv_native_animation.h"
#include "fnv_animation_paths.h"

class TESObject;
class TESObjectREFR;
class TESIdleForm;

using AnimationListOwner = std::unique_ptr<FnvStartup::AnimationFiles, decltype(&FnvStartup::FreeAnimationList)>;

// 0x005ff890: two independently owned arrays precede the directory name
// and filename lists. The second array isn't at a fixed byte offset on x64.
struct IdleAnimationDirectoryEntry {
    explicit IdleAnimationDirectoryEntry(std::string name);
    ~IdleAnimationDirectoryEntry();
    void ReleaseForms();
    void SetFiles(const std::vector<std::string>& files);
    NiFormArray roots, loose;
    std::string directory;
    std::array<std::vector<std::string>, 12> groups;
};

class TESIdleManager {
public:
    ~TESIdleManager();
    void InitializeIdleAnimations();
    void ReleaseStorage_00600030();
    void ClearOwnedForms();
    NiFormArray* GetRootIdleArray(const char*);
    NiFormArray* GetLooseIdleArray(const char*);
    NiFormArray* GetIdleArray(TESForm*);
    TESIdleForm* FindIdleFormForObject(TESObjectREFR*, TESObjectREFR*);
    static void GetIdleDirName(const char*, char*);
    static TESObject* GetCurrentUsedItem();
    static bool GetUsedItemActivate();
    IdleAnimationDirectoryEntry* AddRootIdleArray(const char*, BSSimpleList<const char*>*, bool);
    IdleAnimationDirectoryEntry* Find(const std::string& directory);
    void Rebuild();
    std::vector<TESIdleForm*> loaded;
    bool bInitialized = false;
private:
    std::map<std::string, std::unique_ptr<IdleAnimationDirectoryEntry>> directories;
};
