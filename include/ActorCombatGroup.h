#pragma once

#include "CombatTargetTimestamp.h"

class Actor;
class BGSLoadGameBuffer;
class CombatActor;
class CombatStrategy;
class CombatTarget;
template <class T, unsigned int Growth> class BSSimpleArray;
struct Inner097;
struct Member;

class ActorCombatGroup
{
public:
    // 00985d10: the group slot and the ID precede the target array.
    unsigned slot;
    unsigned id;

    ~ActorCombatGroup();
    Actor* __thiscall GetIntAt(int index);
    CombatActor* GetIntAt(unsigned int index);
    unsigned int __thiscall GetCount();
    bool CombatGroup_IsSearching();
    void FillTargetArray(BSSimpleArray<Actor*, 1024>& actors);
    void FillMemberArray(BSSimpleArray<Actor*, 1024>& actors);
    unsigned int CombatGroup_GetTargetCount();
    Actor* CombatGroup_GetTarget(unsigned int index);
    CombatTarget* CombatGroup_GetCombatTarget(unsigned int index);
    CombatTarget* CombatGroup_GetCombatTargetForNumericID(unsigned int formID);
    CombatTarget* CombatGroup_GetCombatTargetForActor(const Actor* actor);
    void RemoveByTarget(Actor* actor);
    void CombatGroup_RemoveTarget(unsigned int index);
    unsigned int CombatGroup_GetMemberCount();
    unsigned char __thiscall GetByteAtOffset100(int index);
    void* CombatGroup_FindMemberWithStrategyAssignment(int aiAssigment);
    void SetElementValue(int i, int a2);
    CombatTargetTimestamp GetLastDetectedTimestamp(Actor* actor);
    void RemoveActorsNotInGroup(BGSLoadGameBuffer* buffer);
    bool TryGetQuadForState(int state, Inner097* quad, float value);
    void CombatGroup_AddTarget(Actor* apActor);
    void CombatGroup_ForceGroupStrategy(CombatStrategy* strategy);
    unsigned char CombatGroup_IsTarget(void* apActor);
    void CombatGroup_AddMember(CombatActor* member);
    void CombatGroup_CopyTargets(ActorCombatGroup* apGroup);
    void CombatGroup_RemoveMember(CombatActor* member);
};
