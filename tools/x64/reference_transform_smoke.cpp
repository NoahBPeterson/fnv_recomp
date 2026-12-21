// Isolated Win32 fixture: world and scene callbacks are observers, not game providers.
#include <cassert>
#include <cfloat>
#include <cmath>
#include <initializer_list>
#include "NiPoint3.h"
#include "PlacedObjectInfo.h"
#include "PlayerGlobals.h"

static int order;
static bool loading;
struct SaveState { bool BGSSaveLoadGame_GetSaveGameLoading() const { return loading; } } state;
static SaveState* g_BGSSaveLoadGame = &state;

struct NiUpdateData
{
    NiUpdateData(float time, bool controls, bool threaded) { assert(!time && !controls && !threaded); }
};
struct NiAVObject
{
    NiPoint3 moved;
    void NiAVObject_SetTranslate(const NiPoint3& p) { assert(++order == 2); moved = p; }
    void UpdateProperties() { assert(++order == 4); }
    void Update(NiUpdateData&) { assert(++order == 5); }
};
template <class T> struct NiPointer { T* m_pObject; };
struct TESObjectREFR;
struct TESForm {};
struct TESWorldSpace
{
    void RemoveFromPersistentRefData(TESObjectREFR*) { assert(++order == 1); }
    void AddToPersistentRefData(TESObjectREFR*) { assert(++order == 6); }
};
static TESWorldSpace world;
static NiAVObject root, visible;
static bool TESWorldSpace_IsFixedRef(void*) { return true; }
static void bhkNiCollisionObject_ResetSim(NiAVObject* obj, bool recurse)
{
    assert(++order == 3 && obj == &root && recurse);
}
struct TESObjectREFR
{
    PlacedObjectInfo data;
    bool actor, persistent;
    int marked, fallback;
    void* pLoadedData;
    bool IsActor() const { return actor; }
    bool TESObjectREFR_GetRefPersists_005653d0() const { return persistent; }
    TESWorldSpace* TESObjectREFR_GetWorldSpace() const { return &world; }
    NiAVObject* GetNiNode() const { return persistent ? &visible : nullptr; }
    void GetStartingPosition(NiPoint3* p, NiPoint3*, TESForm**, int)
    {
        ++fallback;
        *p = NiPoint3(12, 13, 14);
    }
    void MarkAsModified(unsigned flags) { assert(flags == 2); ++marked; }
    void SetAngleOnReference(NiPoint3);
    void SetAngleFromPoint(const NiPoint3&);
    void SetLocationOnReference(const NiPoint3&);
};
#include "reference_bodies.inl"

static void check(const NiPoint3& p, float x, float y, float z)
{
    assert(p.x == x && p.y == y && p.z == z);
}

int main()
{
    assert(!g_thePlayer);
    TESObjectREFR ref{};
    ref.data.Location = NiPoint3(2048, 2048, 0);
    ref.SetAngleFromPoint(NiPoint3(1, 2, -1));
    check(ref.data.Angle, 1, 2, -1);
    check(ref.data.Location, 2048, 2048, 0);
    ref.actor = true;
    ref.SetAngleFromPoint(NiPoint3(1, 2, -1));
    const auto heading = 6.2831854820251465f - 1;
    check(ref.data.Angle, 1, 2, heading);
    ref.SetLocationOnReference(NiPoint3(8, 9, 10));
    check(ref.data.Angle, 1, 2, heading);
    check(ref.data.Location, 8, 9, 10);
    assert(ref.marked == 3 && !ref.fallback);

    for (float edge : {4096000.f, -4096000.f})
    {
        loading = false;
        ref.SetLocationOnReference(NiPoint3(edge, 0, 2));
        check(ref.data.Location, edge, 0, 2);
        loading = true;
        ref.SetLocationOnReference(NiPoint3(edge, 0, 2));
        check(ref.data.Location, 12, 13, 24);
    }
    assert(ref.fallback == 2);
    ref.SetLocationOnReference(NiPoint3(1, 2, FLT_MAX));
    check(ref.data.Location, 12, 13, 24);
    assert(ref.fallback == 3);

    PositionLoadedData loaded{};
    static_assert(offsetof(PositionLoadedData, node) == 0x14);
    loaded.node.m_pObject = &root;
    ref.pLoadedData = &loaded;
    ref.persistent = true;
    loading = false;
    ref.SetLocationOnReference(NiPoint3(9, -4096001.f, 2));
    check(visible.moved, 12, 13, 24);
    check(ref.data.Angle, 1, 2, heading);
    assert(order == 6 && ref.marked == 9 && ref.fallback == 4);
}
