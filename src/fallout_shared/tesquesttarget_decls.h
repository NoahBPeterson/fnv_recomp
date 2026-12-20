// fallout_shared/tesquesttarget_decls.h: declares quest target and stage data
#ifndef FNV_TESQUESTTARGET_DECLS_H
#define FNV_TESQUESTTARGET_DECLS_H

#include "layout_support.h"
#include "../../include/ExtraDataList.h"
#include "../../include/PerkEntryConditionSet.h"
#include "../../include/TESObjectREFR.h"

#ifndef _WIN64   // a 32-bit layout (4-byte pointers): checked on 32-bit builds
FNV_STATIC_ASSERT(sizeof(PerkEntryConditionSet) == 8);
#endif

// The target prefix accessed by these methods; the teleport path follows it.
class RegionObjectEntry
{
  public:
    unsigned char cFlags;
    unsigned char layoutPadding1[3];
    PerkEntryConditionSet m_kInfoConditions;
    TESObjectREFR* m_pReference;
    void InitItem(TESForm* apOwner);
    PerkEntryConditionSet* GetConditions();
    TESObjectREFR* GetReference(bool abAllowPickUpActor);
};
#ifndef _WIN64   // a 32-bit layout (4-byte pointers): checked on 32-bit builds
FNV_STATIC_ASSERT(offsetof(RegionObjectEntry, m_pReference) == 12);
#endif

class AnimationClipStatus
{
  public:
    unsigned char m_ucClipIdentifier;
    bool m_bCompleted;
};
FNV_STATIC_ASSERT(sizeof(AnimationClipStatus) == 2);

class PlayerQuestData;
class QuestStage
{
  public:
    AnimationClipStatus m_Data;
    BSSimpleList<PlayerQuestData*> m_kStageItems;
    void Load(TESFile* file);
};
#ifndef _WIN64   // a 32-bit layout (4-byte pointers): checked on 32-bit builds
FNV_STATIC_ASSERT(sizeof(QuestStage) == 12);
FNV_STATIC_ASSERT(offsetof(QuestStage, m_kStageItems) == 4);
#endif

// Older INDX chunks occupy eight bytes; the remaining payload is reserved.
struct TESQuestStageLegacyData
{
    AnimationClipStatus data;
    unsigned int reserved;
};
FNV_STATIC_ASSERT(sizeof(TESQuestStageLegacyData) == 8);

int __cdecl Warning(const char* format, ...);
#endif
