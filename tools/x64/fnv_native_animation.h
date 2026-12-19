#pragma once

template<class T> class BSSimpleList;
class TESIdleForm;
class NiFormArray;

namespace FnvStartup {
using AnimationFiles = BSSimpleList<const char*>;

void CreateIdleAnimationManager();
void DestroyIdleAnimationManager();
void PreloadPlayerAnimations(const char* firstPersonSkeleton, const char* playerModel);
void RebuildAnimationLists();
void AddLoadedIdle(TESIdleForm* form);
void InitializeLoadedIdles();
void ClearLoadedIdles(bool releaseDirectories);
bool IdlesInitialized();
NiFormArray* GetIdleForms(TESIdleForm* form, bool loose, bool create);

// ModelLoader consumes the strings and then the emptied list. These are
// independent copies, never pointers into the manager's directory entries.
AnimationFiles* BuildKFFileList(const char* path, bool locomotion, bool includeBase, int group);
AnimationFiles* PlayerAnimationList(const char* skeleton, bool toddler, bool female);
void FreeAnimationList(AnimationFiles* files);
}
